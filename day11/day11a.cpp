#include "../timer.h"

#include <fstream>
#include <print>
#include <regex>
#include <set>
#include <string>
#include <variant>

namespace
{
    using Number = std::int64_t;
    using Numbers = std::set<Number>;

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

    using Instructions = std::deque<Instruction>;

    struct ShouldExecute
    {
        Number value;

        bool operator()(const std::monostate) const
        {
            return true;
        }

        bool operator()(const LessThan& lt) const
        {
            return value < lt.number;
        }

        bool operator()(const GreaterThan& gt) const
        {
            return value > gt.number;
        }
    };

    struct ExecuteOperation
    {
        Number value;

        Number operator()(const APlusX& aplusx)
        {
            return value + aplusx.x;
        }

        Number operator()(const XMinusA& xminusa)
        {
            return xminusa.x - value;
        }
    };

    Number Execute(const Instructions& instructions, Number currentValue)
    {
        for (const auto& instruction : instructions)
        {
            if (visit(ShouldExecute{currentValue}, instruction.condition))
            {
                currentValue = visit(ExecuteOperation{currentValue}, instruction.operation);
            }
        }
        return currentValue;
    }

} // namespace

int main()
{
    Timer         _;
    std::ifstream input{"input.txt"};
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

    const auto result = Execute(instructions, 2026);

    std::println("result: {}", result);
}
