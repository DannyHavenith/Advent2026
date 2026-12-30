#include "../timer.h"

#include <algorithm>
#include <cassert>
#include <deque>
#include <fstream>
#include <limits>
#include <print>
#include <ranges>
#include <set>
#include <string>
#include <thread>
#include <unordered_map>

namespace
{
    using Map = std::vector<std::string>;

    using Position = std::array<unsigned int, 2>;
    using Positions = std::vector<Position>;
    using Distance = std::uint16_t;
    using Index = std::uint8_t;
    using Indexes = std::set<Index>;
    using Distances = std::unordered_map<Index, Distance>;
    using RobotShelterDistances = std::vector<Distances>;
    using PosDistance = std::pair<Position, Distance>;
    using Number = std::uint64_t;

    template <typename Container>
    Indexes IndexesOf(const Container& c)
    {
        return std::views::iota(0u, size(c)) | std::ranges::to<Indexes>();
    }

    std::pair<Positions, Positions> Scan(const Map& m)
    {
        Positions robots;
        Positions shelters;
        for (auto row : IndexesOf(m))
        {
            for (auto col : IndexesOf(m[0]))
            {
                if (m[row][col] == '@')
                {
                    robots.push_back({row, col});
                }
                else if (m[row][col] == 'S')
                {
                    shelters.push_back({row, col});
                }
            }
        }
        return {robots, shelters};
    }

    char& At(Map& m, const Position& p)
    {
        return m[p[0]][p[1]];
    }

    void PrintMap([[maybe_unused]] const Map& m)
    {
        //        std::print("\033[2J"); // clear screen;
#ifndef NDEBUG
        std::print("\033[s"); // save position
        for (const auto& row : m)
        {
            for (const auto& c : row)
            {
                if (c == 'O' or c == 'o')
                {
                    std::print("\033[31m{}\033[0m", c);
                }
                else
                {
                    std::print("{}", c);
                }
            }
            std::println();
        }
        std::print("\033[u"); // restore position

        using namespace std::literals;
        std::this_thread::sleep_for(20ms);
#endif
    }

    Distances FindPathsToShelter(Map m, Position start, const Positions& shelters)
    {
        std::deque<PosDistance> workList = {{start, 0}};
        Distances               distances;
        while (size(distances) < size(shelters) and not workList.empty())
        {
            const auto [current, distance] = workList.front();
            workList.pop_front();
            // At(m, current) = 'O'; // don't revisit
            for (const auto [x, y] : std::vector<std::pair<int, int>>{{-1, 0}, {0, -1}, {0, 1}, {1, 0}})
            {
                const Position neighbour = {current[0] + x, current[1] + y};
                if (At(m, neighbour) == '.')
                {
                    At(m, neighbour) = 'o';
                    workList.emplace_back(neighbour, distance + 1);
                }
                else if (At(m, neighbour) == 'S')
                {
                    const auto it = std::ranges::find(shelters, neighbour);
                    assert(it != end(shelters));
                    distances[std::distance(begin(shelters), it)] = distance + 1;
                    break;
                }
            }
            PrintMap(m);
        }
        return distances;
    }

    Number ShortestCombination(
        const RobotShelterDistances&          distances,
        RobotShelterDistances::const_iterator currentRobot,
        Indexes                               sheltersLeft,
        Number                                sumSoFar = 0)
    {
        if (currentRobot == end(distances))
        {
            return sumSoFar;
        }

        Number min = std::numeric_limits<Number>::max();
        for (const auto& [shelter, distance] : *currentRobot)
        {
            if (sheltersLeft.contains(shelter))
            {
                auto newShelters = sheltersLeft;
                newShelters.erase(shelter);
                const auto candidate =
                    ShortestCombination(distances, ++currentRobot, newShelters, sumSoFar + distance);
                if (candidate < min)
                {
                    min = candidate;
                }
            }
        }
        return min;
    }

    Number Solve(Map& m)
    {
        const auto [robots, shelters] = Scan(m);
        RobotShelterDistances distances;
        for (const auto robotPosition : robots)
        {
            distances.push_back(FindPathsToShelter(m, robotPosition, shelters));
        }

        return ShortestCombination(distances, begin(distances), IndexesOf(shelters));
    }
} // namespace

int main()
{
    Timer         _;
    std::ifstream input{"input.txt"};
    std::string   line;

    Map         currentMap;
    std::size_t product = 1;
    while (getline(input, line))
    {
        if (line.empty())
        {
            product *= Solve(currentMap);
            currentMap.clear();
        }
        else
        {
            currentMap.push_back(line);
        }
    }
    if (not currentMap.empty())
    {
        product *= Solve(currentMap);
    }

    std::println("Product: {}", product);
}
