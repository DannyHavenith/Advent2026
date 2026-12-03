#include "../timer.h"

#include <cassert>
#include <fstream>
#include <iostream>
#include <ranges>
#include <set>
#include <string>

namespace
{
    using Map = std::vector<std::string>;
    using Position = std::array<std::int16_t, 2>;
    using Positions = std::set<Position>;
    using Count = std::uint32_t;
    constexpr auto row = 0;
    constexpr auto col = 1;

    Positions ToPositions(const Map& map)
    {
        Positions result;
        for (const auto& mapRow : std::views::enumerate(map))
        {
            for (const auto& mapCol : std::views::enumerate(get<1>(mapRow)))
            {
                if (get<1>(mapCol) == '#')
                {
                    result.insert(
                        {static_cast<std::uint8_t>(get<0>(mapRow)), static_cast<std::uint8_t>(get<0>(mapCol))});
                }
            }
        }
        return result;
    }

} // namespace

int main()
{
    Timer         _;
    std::ifstream input{"input.txt"};
    std::string   line;

    Map   map;
    Count squares = 0;
    while (getline(input, line))
    {
        map.push_back(line);
    }

    assert(not map.empty());

    auto       positions = ToPositions(map);
    const auto width = size(map[0]);

    // for every unique pair of positions...
    for (auto secondIterator = begin(positions); secondIterator != end(positions); ++secondIterator)
    {
        for (auto firstIterator = begin(positions); firstIterator != secondIterator; ++firstIterator)
        {
            const auto& first = *firstIterator;
            const auto& second = *secondIterator;

            // only look in the upper left quadrant for another tree
            if (first[col] < second[col])
            {
                // after finding a pair of trees, look at the coordinates where
                // two other trees should be to make this a (rotated) square.
                const auto rowOffset = second[row] - first[row];
                const auto colOffset = second[col] - first[col];
                const auto thirdRow = first[row] - colOffset;
                const auto thirdCol = first[col] + rowOffset;
                const auto fourthRow = thirdRow + rowOffset;
                const auto fourthCol = thirdCol + colOffset;

                if (thirdRow >= 0 and static_cast<size_t>(fourthCol) < width and map[thirdRow][thirdCol] == '#' and
                    map[fourthRow][fourthCol] == '#')
                {
                    ++squares;
                }
            }
        }
    }

    std::cout << "sum: " << squares << '\n';
}
