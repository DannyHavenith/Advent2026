#include "../timer.h"

#include <fstream>
#include <iostream>
#include <string>

namespace
{
    using Count = std::uint32_t;
    using Step = std::int8_t;
    using Stock = std::array<Count, 6>;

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

} // namespace

int main()
{
    Timer         _;
    std::ifstream input{"input.txt"};

    std::string line;
    getline(input, line);

    Stock stock = {};
    for (const auto c : line)
    {
        stock[ToStep(c)]++;
    }

    Step  state = 0;
    Count distance = 0;
    while (true)
    {
        auto stepDistance = 6;
        while (stock[state] == 0 and stepDistance)
        {
            // state  + 5 ~ state - 1 (mod 6)
            state = static_cast<Step>((state + 5) % 6);
            --stepDistance;
        }
        if (not stepDistance) break;

        distance += stepDistance;
        stock[state]--;
    }

    std::cout << "distance: " << distance << '\n';
}
