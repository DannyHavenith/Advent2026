#include "../timer.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <string>

namespace
{
    using Step = std::int8_t;
    using Program = std::vector<Step>;

    auto ToStep(char c)
    {
        using namespace std::string_literals;
        if (c == 'r') return 0;
        if (c == 'o') return 1;
        if (c == 'y') return 2;
        if (c == 'g') return 3;
        if (c == 'b') return 4;
        if (c == 'v') return 5;

        throw std::runtime_error("unexpected input: "s + std::string{c, 1});
    }

    auto ToProgram(std::string_view s)
    {
        Program program;
        std::transform(begin(s), end(s), std::back_inserter(program), ToStep);
        return program;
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
