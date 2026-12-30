#include "../timer.h"

#include <fstream>
#include <functional>
#include <numeric>
#include <print>
#include <regex>
#include <set>
#include <string>

namespace
{
    using Number = std::uint32_t;
    using Function = std::function<Number(Number)>;
    using Functions = std::vector<Function>;

    Number Oct(Number in)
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

    auto ParseButtons(const std::string& buttons)
    {
        using namespace std::placeholders;
        using It = std::sregex_iterator;
        //                                        v-1     v-2    v-3   v-4 & 5      v-6   v-7
        const std::regex buttonDefinition{R"(\[(?:(\d+)|\*(\d+)|/(\d+)|(\d+)->(\d+)|(oct)|(bksp))\])"};

        Functions functions;
        for (const auto& m :
             std::ranges::subrange(It{begin(buttons), end(buttons), buttonDefinition}, std::default_sentinel))
        {
            if (auto& s = m[1]; s.matched)
            {
                functions.push_back([c = stoi(s)](Number n) { return n * 10 + c; });
            }
            if (auto& s = m[2]; s.matched)
            {
                functions.push_back([c = stoi(s)](Number n) { return n * c; });
            }
            if (auto& s = m[3]; s.matched)
            {
                functions.push_back([c = stoi(s)](Number n) { return n / c; });
            }
            if (auto& s = m[4]; s.matched)
            {
                functions.push_back(std::bind(ReplaceDigit, _1, stoi(s), stoi(m[5])));
            }
            if (auto& s = m[6]; s.matched)
            {
                functions.push_back(Oct);
            }
            if (auto& s = m[7]; s.matched)
            {
                functions.push_back([](Number n) { return n / 10; });
            }
        }

        return functions;
    }

    void Generate(std::set<Number>& result, Number value, const Functions& functions)
    {
        // return if the value is more than 4 digits or if we already have seen this value.
        if (value > 9999 or not result.insert(value).second) return;

        for (const auto& f : functions)
        {
            Generate(result, f(value), functions);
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
    Generate(uniqueValues, 0, ParseButtons(line));

    auto sum = std::accumulate(begin(uniqueValues), end(uniqueValues), 0u);

    std::println("Sum = {}, unique value count = {}", sum, size(uniqueValues));
}
