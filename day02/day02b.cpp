#include "../timer.h"

#include <fstream>
#include <iostream>
#include <string>

namespace
{
    using Count = std::uint32_t;
    using Step = std::int8_t;
    using Stock = std::array<Count, 7>; // one larger than strictly necessary see algorithm

    auto ToStep(char c)
    {
        using namespace std::string_literals;
        return "roygbv"s.find(c);
    }

} // namespace

int main()
{
    Timer         _;
    std::ifstream input{"input.txt"};

    std::string line;
    getline(input, line);

    // count how many steps we have of each kind.
    Stock stock = {};
    for (const auto c : line)
    {
        stock[ToStep(c)]++;
    }
    stock[6] = stock[0];

    Step  state = 6;
    Count distance = 0;
    while (true)
    {
        auto stepDistance = 6;
        while (state and stock[state] == 0)
        {
            --state;
            --stepDistance;
        }

        if (not state) break;

        distance += stepDistance;
        stock[state]--;
        distance += 6 * stock[state];
        stock[state] = 0;
    }

    std::cout << "distance: " << distance << '\n';
}
