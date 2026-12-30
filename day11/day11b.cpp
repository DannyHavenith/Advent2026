#include "../timer.h"

#include <algorithm>
#include <cassert>
#include <fstream>
#include <limits>
#include <print>
#include <regex>
#include <set>
#include <string>
#include <unordered_set>
#include <variant>

namespace
{
    using Number = std::int64_t;
    using Count = std::uint64_t;

    using ClosedRange = std::pair<Number, Number>;

    // Account how many unique numbers in the original input lead to each number
    // in a range, i.e. how many numbers "claim" to be the source of a given
    // output number in each range.
    using Claims = std::map<ClosedRange, Count>;
    using Claim = Claims::value_type;

    constexpr Number plusInfinity = std::numeric_limits<Number>::max();
    constexpr Number minusInfinity = std::numeric_limits<Number>::min();

    Number FirstValue(const Claim& claim)
    {
        return claim.first.first;
    }

    Number LastValue(const Claim& claim)
    {
        return claim.first.second;
    }

    Count Quantity(const Claim& claim)
    {
        return claim.second;
    }

    // infinity-safe addition if infinity is on the left hand side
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
        Condition condition;
        Operation operation;
    };

    using Instructions = std::vector<Instruction>;

    struct SplitClaimsOnCondition
    {
        using TwoClaims = std::array<Claims, 2>;
        const Claims& claimsInput;

        TwoClaims operator()(std::monostate) const
        {
            return {claimsInput, {}};
        }

        TwoClaims operator()(const LessThan& lt) const
        {
            return SplitClaims(lt.number);
        }

        TwoClaims operator()(const GreaterThan& gt) const
        {
            auto result = SplitClaims(gt.number + 1);
            swap(result[0], result[1]);
            return result;
        }

    private:
        TwoClaims SplitClaims(Number lowerBound) const
        {
            TwoClaims  result;
            auto       it = begin(claimsInput);
            const auto claimsEnd = end(claimsInput);
            while (it != claimsEnd and LastValue(*it) < lowerBound)
            {
                result[0].insert(*it);
                ++it;
            }

            if (it != claimsEnd and FirstValue(*it) < lowerBound)
            {
                result[0].emplace(ClosedRange{FirstValue(*it), lowerBound - 1}, Quantity(*it));
                result[1].emplace(ClosedRange{lowerBound, LastValue(*it)}, Quantity(*it));
                ++it;
            }

            while (it != claimsEnd)
            {
                result[1].insert(*it);
                ++it;
            }

            return result;
        }
    };

    struct ApplyOperation
    {
        const Claims& claimsInput;

        Claims operator()(const APlusX& apx)
        {
            return Add(claimsInput, apx.x);
        }

        Claims operator()(const XMinusA& xma)
        {
            return Add(Negate(claimsInput), xma.x);
        }

    private:
        Claims Add(const Claims& input, Number n)
        {
            Claims result;
            std::ranges::transform(
                input,
                inserter(result, end(result)),
                [n](const auto& claim)
                { return Claim{{::Add(FirstValue(claim), n), ::Add(LastValue(claim), n)}, Quantity(claim)}; });
            return result;
        }

        Claims Negate(const Claims& input)
        {
            Claims result;
            std::ranges::transform(
                input,
                inserter(result, begin(result)),
                [](const auto& claim) { return Claim{{-LastValue(claim), -FirstValue(claim)}, Quantity(claim)}; });
            return result;
        }
    };

    Claims MergeClaims(const Claims& l, const Claims& r)
    {
        auto lit = begin(l);
        auto rit = begin(r);

        if (lit == end(l)) return r;
        if (rit == end(r)) return l;

        Claims result;

        auto lowerPointer = &lit;
        auto higherPointer = &rit;

        auto startValue = minusInfinity;

        while (lit != end(l) and rit != end(r))
        {
            if ((*lowerPointer)->first > (*higherPointer)->first)
            {
                swap(lowerPointer, higherPointer);
            }
            auto& lower = *lowerPointer;
            auto& higher = *higherPointer;

            // from here on, lower is an iterator to a range that is less than
            // or equal than the range that higher refers to.

            // make sure that startValue is within *lower
            startValue = std::max(startValue, FirstValue(*lower));
            if (startValue == FirstValue(*higher))
            {
                auto endValue = std::min(LastValue(*lower), LastValue(*higher));
                result.insert({{startValue, endValue}, Quantity(*higher) + Quantity(*lower)});
                startValue = endValue + 1;
            }
            else
            {
                auto endValue = std::min(FirstValue(*higher) - 1, LastValue(*lower));
                result.insert({{startValue, endValue}, Quantity(*lower)});
                startValue = endValue + 1;
            }

            if (LastValue(*lower) < startValue) ++lower;
            if (LastValue(*higher) < startValue) ++higher;
        }

        if (lit != end(l))
        {
            lowerPointer = &lit;
        }
        else if (rit != end(r))
        {
            lowerPointer = &rit;
        }
        else
        {
            return result;
        }
        auto& lower = *lowerPointer;
        startValue = std::max(startValue, FirstValue(*lower));
        result.insert({{startValue, LastValue(*lower)}, Quantity(*lower)});
        ++lower;
        while (lit != end(l) or rit != end(r))
        {
            result.insert(*lower++);
        }

        return result;
    }

    Claims Execute(const Instruction& i, const Claims& input)
    {
        const auto [claimsOnTrue, claimsOnFalse] = visit(SplitClaimsOnCondition{input}, i.condition);
        return MergeClaims(visit(ApplyOperation{claimsOnTrue}, i.operation), claimsOnFalse);
    }

    Claims Execute(const Instructions& instructions, Claims currentClaims)
    {
        for (const auto& i : instructions)
        {
            currentClaims = Execute(i, currentClaims);
        }
        return currentClaims;
    }

    Count CountClaims(const Instructions& instructions, Number output)
    {
        const auto allNumbers = Claims{{{minusInfinity, plusInfinity}, 1}};

        const auto executionResult = Execute(instructions, allNumbers);
        const auto it = std::ranges::find_if(
            executionResult,
            [output](const auto& claim) { return FirstValue(claim) <= output and LastValue(claim) >= output; });

        assert(it != end(executionResult));

        return Quantity(*it);
    }

} // namespace

int main()
{
    Timer         _;
    std::ifstream input{"input.txt"};
    std::string   line;
    //                                             1         2                        3       4
    const std::regex somePattern{"acc = (?:acc \\+ (-?\\d+)|(-?\\d+) - acc)(?: if acc (<|>) (-?\\d+))?"};
    std::smatch      match;

    Instructions instructions;
    while (getline(input, line) and std::regex_match(line, match, somePattern))
    {
        Instruction instruction{};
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
