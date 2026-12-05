#include "../timer.h"

#include <fstream>
#include <iostream>
#include <ranges>
#include <string>

namespace
{
    using Step = std::int8_t;
    using Program = std::vector<Step>;

    auto ToStep(char c)
    {
        using namespace std::string_literals;
        return "roygbv"s.find(c);
    }

    auto ToProgram(std::string_view s)
    {
        using namespace std::views;
        using namespace std::ranges;
        return s | transform(ToStep) | to<Program>();
    }

    auto Distance(Step start, Step end)
    {
        // distance in range 1-6 where start == end has a distance of 6
        return ((end - start + 5) % 6) + 1;
    }

    auto Distance(const Program& p)
    {
        Step        state = 0;
        std::size_t distance = 0;
        for (const auto step : p)
        {
            distance += Distance(state, step);
            state = step;
        }
        return distance;
    }
} // namespace

int main()
{
    Timer         _;
    std::ifstream input{"input.txt"};

    std::string line;
    getline(input, line);

    const auto distance = Distance(ToProgram(line));

    std::cout << "distance: " << distance << '\n';
}
