#include "../timer.h"

#include <fstream>
#include <iostream>
#include <numeric>
#include <regex>
#include <set>
#include <string>

namespace
{
    using Number = std::uint32_t;
    using Function = std::function<Number(Number)>;
    using Functions = std::vector<Function>;

    const std::regex buttonDefinition{R"(\[((\d+)|(\*\d+)|(/\d+)|(\d+)->(\d+)|(oct)|(bksp))\])"};
    Number           Oct(Number in)
    {
        Number acc = 0;
        Number multiplier = 1;
        while (in)
        {
            acc += multiplier * (in % 8);
            in /= 8;
            multiplier *= 10;
        }
        return acc;
    }

    Number ReplaceDigit(Number in, Number from, Number to)
    {
        Number acc = 0;
        Number multiplier = 1;
        if (in == from) return to;
        while (in)
        {
            auto digit = (in % 10);
            if (digit == from) digit = to;
            acc += multiplier * digit;

            in /= 10;
            multiplier *= 10;
        }
        return acc;
    }

    auto ParseButtons(const std::string&)
    {
        const Functions functions{
            [](Number n) { return ReplaceDigit(n, 0, 9); },
            [](Number n) { return 10 * n + 5; },
            [](Number n) { return ReplaceDigit(n, 1, 9); },
            Oct,
            [](Number n) { return n * 7; },
            [](Number n) { return n / 10; },
            [](Number n) { return 10 * n + 7; },
            [](Number n) { return n * 9; },
            [](Number n) { return n / 3; },
        };
        // [](Number n) { return 10 * n + 9; },
        // [](Number n) { return n * 9; },
        // [](Number n) { return n / 2; },
        // [](Number n) { return ReplaceDigit(n, 1, 9); },
        // Oct,
        // [](Number n) { return n / 10; },
        // };
        // using It = std::sregex_iterator;
        // for (auto it = It{begin(buttons), end(buttons), buttonDefinition}; it != It{}; ++it)
        // {
        //     std::cout << (*it)[0] << '\n';
        // }

        return functions;
    }

    void Generate(std::set<Number>& result, Number value, const Functions& functions, int depth)
    {
        result.insert(value);
        if (depth == 0) return;
        for (const auto& f : functions)
        {
            Generate(result, f(value), functions, depth - 1);
        }
    }

} // namespace

int main()
{
    Timer         _;
    std::ifstream input{"input.txt"};
    std::string   line;

    std::smatch match;

    getline(input, line);

    std::set<Number> uniqueValues;
    Generate(uniqueValues, 0, ParseButtons(line), 3);

    auto sum = std::accumulate(begin(uniqueValues), end(uniqueValues), 0u);

    std::cout << "sum: " << sum << '\n';
}
