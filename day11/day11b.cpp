#include "../timer.h"

#include <algorithm>
#include <cassert>
#include <fstream>
#include <limits>
#include <print>
#include <regex>
#include <set>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <variant>

namespace
{
    using Number = std::int64_t;
    using Count = std::uint64_t;
    // I'm fully aware that having 2 boundaries is redundant, but it makes debugging so much easier if needed.
    using Range = std::pair<Number, Number>;
    using Claims = std::map<Range, Count>;
    using Claim = Claims::value_type;

    constexpr Number plusInfinity = std::numeric_limits<Number>::max();
    constexpr Number minusInfinity = std::numeric_limits<Number>::min();

    Number Begin(const Claim& claim)
    {
        return claim.first.first;
    }

    Number End(const Claim& claim)
    {
        return claim.first.second;
    }

    Number Add(Number l, Number r)
    {
        if (l == plusInfinity) return l;
        if (l == minusInfinity) return l;
        return l + r;
    }

    struct LessThan
    {
        Number number;
    };

    struct GreaterThan
    {
        Number number;
    };

    using Condition = std::variant<std::monostate, LessThan, GreaterThan>;

    struct APlusX
    {
        Number x;
    };

    struct XMinusA
    {
        Number x;
    };

    using Operation = std::variant<APlusX, XMinusA>;

    struct Instruction
    {
        Condition   condition;
        Operation   operation;
        std::string text;
    };

    using Instructions = std::vector<Instruction>;

    // bool IsConditional(const Instruction& i)
    // {
    //     return (not holds_alternative<std::monostate>(i.condition));
    // }

    struct ConditionalRangeIterator
    {
        const Claims&                     claims;
        std::function<void(const Claim&)> f;

        void operator()(std::monostate) const
        {
            std::ranges::for_each(claims, f);
        }

        void operator()(const LessThan& lt) const
        {
            auto it = begin(claims);

            // first iterate over all claims that are completely below lt.number
            while (End(*it) <= lt.number)
            {
                f(*it);
                ++it;
            }

            if (Begin(*it) == lt.number) return;

            f({{it->first.first, lt.number}, it->second});
        }

        void operator()(const GreaterThan& gt) const
        {
            auto upperBoundPos = std::ranges::upper_bound(
                claims, gt.number, std::less{}, [](const auto& claim) { return End(claim); });

            // [b, e), e > gt.number
            if (upperBoundPos != end(claims))
            {
                // if the first claim partiall falls in the range, add it partially.
                if (upperBoundPos->first.first <= gt.number)
                {
                    f({{gt.number + 1, upperBoundPos->first.second}, upperBoundPos->second});
                    ++upperBoundPos;
                }

                while (upperBoundPos != end(claims))
                {
                    f(*upperBoundPos++);
                }
            }
        }
    };

    void ForClaimsIn(const Claims& claims, Condition c, std::function<void(const Claim&)> f)
    {
        std::visit(ConditionalRangeIterator{claims, f}, c);
    }

    struct NegateCondition
    {
        Condition operator()(std::monostate) const
        {
            return GreaterThan{plusInfinity};
        }

        Condition operator()(const LessThan& lt) const
        {
            return GreaterThan{lt.number - 1};
        }

        Condition operator()(const GreaterThan& gt) const
        {
            return LessThan{gt.number + 1};
        }
    };

    void AddClaim(Claims& claims, const Claim& claim)
    {
        Claims                              newClaims;
        std::vector<Claims::const_iterator> toBeRemoved;

        // claim = [cb, ce)

        auto lower = std::ranges::upper_bound(claims, Begin(claim), std::less{}, &End);
        // lower -> [lb, le)
        // lb <= cb < le

        const auto upper = std::ranges::lower_bound(claims, End(claim), std::less{}, &End);
        // upper -> [ub, ue)
        // ub < ce <= ue

        if (upper == lower)
        {
            toBeRemoved.push_back(lower);
            if (Begin(claim) != Begin(*lower))
            {
                newClaims[{upper->first.first, Begin(claim)}] = upper->second;
            }
            newClaims[{Begin(claim), End(claim)}] = upper->second + claim.second;
            if (End(claim) != upper->first.second)
            {
                newClaims[{End(claim), upper->first.second}] = upper->second;
            }
        }
        else
        {

            if (Begin(claim) != Begin(*lower))
            {
                toBeRemoved.push_back(lower);
                newClaims[{Begin(*lower), Begin(claim)}] = lower->second;
                newClaims[{Begin(claim), End(*lower)}] = lower->second + claim.second;
                ++lower;
            }
            while (End(*lower) < End(claim))
            {
                lower->second += claim.second;
                ++lower;
            }
            if (End(claim) != End(*lower))
            {
                toBeRemoved.push_back(lower);
                newClaims[{Begin(*lower), End(claim)}] = lower->second + claim.second;
                newClaims[{End(claim), End(*lower)}] = lower->second;
            }
        }

        for (const auto removal : toBeRemoved)
        {
            claims.erase(removal);
        }

        claims.insert(begin(newClaims), end(newClaims));
    }

    Condition Not(const Condition& c)
    {
        return std::visit(NegateCondition{}, c);
    };

    Number Negate(Number n)
    {
        if (n == minusInfinity) return plusInfinity;
        if (n == plusInfinity) return minusInfinity;
        return -n;
    }

    struct ClaimTransformer
    {
        const Claim& claim;

        Claim operator()(const XMinusA& xmina) const
        {

            return {
                {Add(Add(Negate(End(claim)), xmina.x), 1), Add(Add(Negate(Begin(claim)), xmina.x), 1)},
                claim.second};
        }

        Claim operator()(const APlusX& aplusx) const
        {
            return {{Add(Begin(claim), aplusx.x), Add(End(claim), aplusx.x)}, claim.second};
        }
    };

    Claim TransformClaim(const Operation& op, const Claim& claim)
    {
        return std::visit(ClaimTransformer{claim}, op);
    }

    void AssertClaims(const Claims& claims)
    {
        if (claims.empty()) throw std::runtime_error("claims should not be empty");

        auto lastBoundary = End(*begin(claims));
        for (const auto& claim : claims | std::views::drop(1))
        {
            if (Begin(claim) != lastBoundary) throw std::runtime_error("claim overlap/gap");
            if (Begin(claim) >= End(claim)) throw std::runtime_error("zero-sized claim");
            lastBoundary = End(claim);
        }
    }

    void ForwardClaim(Claims& claims, const Instruction& instruction)
    {
        Claims newClaims{{{minusInfinity, plusInfinity}, 0}};
        ForClaimsIn(claims, Not(instruction.condition), [&newClaims](const Claim& c) { AddClaim(newClaims, c); });
        AssertClaims(newClaims);
        ForClaimsIn(
            claims,
            instruction.condition,
            [&newClaims, &instruction](const Claim& c)
            {
                //
                AddClaim(newClaims, TransformClaim(instruction.operation, c));
            });
        AssertClaims(newClaims);
        claims = std::move(newClaims);
    }

    Claims CalculateClaims(const Instructions& instructions)
    {
        Claims claims{{{minusInfinity, plusInfinity}, 1}};
        for (const auto& instruction : instructions)
        {
            ForwardClaim(claims, instruction);
        }

        return claims;
    }

    Count CountClaims(const Instructions& instructions, Number claimed)
    {
        const auto claims = CalculateClaims(instructions);
        const auto claimPos = std::ranges::lower_bound(claims, claimed, std::less{}, End);
        assert(claimPos != end(claims));

        return claimPos->second;
    }

} // namespace

int main()
{
    Timer         _;
    std::ifstream input{"example.txt"};
    std::string   line;

    const std::regex somePattern{"acc = (?:acc \\+ (-?\\d+)|(-?\\d+) - acc)(?: if acc (<|>) (-?\\d+))?"};
    std::smatch      match;

    Instructions instructions;
    while (getline(input, line) and std::regex_match(line, match, somePattern))
    {
        Instruction instruction{};
        instruction.text = match[0];
        if (match[3] == "<")
        {
            instruction.condition = LessThan{stol(match[4])};
        }
        else if (match[3] == ">")
        {
            instruction.condition = GreaterThan{stol(match[4])};
        }

        if (match[1].matched)
        {
            instruction.operation = APlusX{stol(match[1])};
        }
        else if (match[2].matched)
        {
            instruction.operation = XMinusA{stol(match[2])};
        }

        instructions.push_back(instruction);
    }

    const auto count = CountClaims(instructions, 2026);

    std::println("Starters count: {}", count);
}
