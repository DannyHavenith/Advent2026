#include "../timer.h"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <deque>
#include <fstream>
#include <limits>
#include <map>
#include <print>
#include <queue>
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
    using Priority = std::array<Distance, 2>; // [distance from start, estimated distance to shelter]
    using Index = std::uint8_t;
    using Indexes = std::set<Index>;
    using Distances = std::unordered_map<Index, Distance>;
    using PosDistance = std::pair<Position, Distance>;
    using PriorityPositions = std::pair<Priority, Positions>;

    struct PositionHash
    {
        std::size_t operator()(const Position& p) const noexcept
        {
            std::size_t seed = std::hash<unsigned int>{}(p[0]);
            std::size_t h2 = std::hash<unsigned int>{}(p[1]);
            // Boost-style hash_combine to reduce collisions vs. plain XOR
            seed ^= h2 + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2);
            return seed;
        }
    };

    // for memoization
    using DistancesCache = std::unordered_map<Position, Distance, PositionHash>;

    Distance DistanceFromStart(const PriorityPositions& pp)
    {
        return pp.first[0];
    }

    Distance EstimatedCostToEnd(const PriorityPositions& pp)
    {
        return pp.first[1];
    }

    using Number = std::uint64_t;

    constexpr std::array<std::pair<int, int>, 4> neighbourOffsets{{{-1, 0}, {0, -1}, {0, 1}, {1, 0}}};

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

    char At(const Map& m, const Position& p)
    {
        return m[p[0]][p[1]];
    }

#ifdef NDEBUG
    void PrintMap(
        const Map&,
        const Positions&,
        const std::map<Positions, Distance>&,
        Distance,
        std::size_t,
        bool = true)
    {
    }
#else
    void PrintMap(
        const Map&                           m,
        const Positions&                     positions,
        const std::map<Positions, Distance>& history,
        Distance                             distance,
        std::size_t                          workListSize,
        bool                                 forced = false)
    {
        using namespace std::chrono;
        using TimePoint = steady_clock::time_point;
        using namespace std::views;

        static TimePoint          lastDisplayTime = TimePoint{};
        static std::set<Position> unshown;
        unshown.insert(begin(positions), end(positions));

        if (steady_clock::now() - lastDisplayTime < 5ms and not forced)
        {
            return;
        }

        const auto historyPositions = history | keys | join | std::ranges::to<std::set<Position>>();
        std::print("\033[2J"); // clear screen;
        std::print("\033[s");  // save position
        std::println("Distance: {:05}, worklist size: {:05}", distance, workListSize);
        auto rowCount = 0u;
        for (const auto& row : m)
        {
            auto colCount = 0u;
            for (const auto& c : row)
            {
                if (unshown.contains({rowCount, colCount}))
                {
                    std::print("\033[31m@\033[0m");
                }
                else if (historyPositions.contains({rowCount, colCount}) and c != 'S')
                {
                    std::print("o");
                }
                else
                {
                    std::print("{}", c);
                }
                ++colCount;
            }
            ++rowCount;
            std::println();
        }
        std::print("\033[u"); // restore position

        lastDisplayTime = steady_clock::now();
        unshown.clear();
    }
#endif

    // Do a quickie BFS to find the shelter reachable from a (robot-) starting
    // position.
    std::pair<Position, Distance> FindShelter(Map m, Position start)
    {
        std::deque<PosDistance> workList = {{start, 0}};
        Distances               distances;
        while (not workList.empty())
        {
            const auto [current, distance] = workList.front();
            workList.pop_front();
            // At(m, current) = 'O'; // don't revisit
            for (const auto& [x, y] : neighbourOffsets)
            {
                const Position neighbour = {current[0] + x, current[1] + y};
                if (At(m, neighbour) == '.' or At(m, neighbour) == '@')
                {
                    At(m, neighbour) = 'o';
                    workList.emplace_back(neighbour, distance + 1);
                }
                else if (At(m, neighbour) == 'S')
                {
                    return {neighbour, distance + 1};
                }
            }
        }

        throw std::runtime_error("we shouldn't be here");
        return {{0, 0}, std::numeric_limits<Distance>::max()};
    }

    Positions NewState(const Map& m, const Positions& state, int dx, int dy)
    {
        Positions result;
        result.reserve(size(state));
        std::ranges::transform(
            state,
            std::back_inserter(result),
            [&m, dx, dy](const Position& pos)
            {
                Position newPos{pos[0] + dx, pos[1] + dy};
                return (At(m, newPos) == '#') ? pos : newPos;
            });

        return result;
    }

    struct CompareByCost
    {
        const Positions& targetState;

        bool operator()(const PriorityPositions& left, const PriorityPositions& right) const
        {
            return DistanceFromStart(left) + EstimatedCostToEnd(left) >
                   DistanceFromStart(right) + EstimatedCostToEnd(right);
        }
    };

    Distance ManhattanDistance(const Position& l, const Position& r)
    {
        return std::abs(static_cast<long>(l[0]) - static_cast<long>(r[0])) +
               std::abs(static_cast<long>(l[1]) - static_cast<long>(r[1]));
    }

    Distance ShortestDistanceToShelter(const Position& p, const Map& m)
    {
        return FindShelter(m, p).second;
    }

    Distance EstimatedDistance(const Positions& left, const Positions& right)
    {
        using namespace std::views;
        return std::ranges::max(
            zip(left, right) | transform([](const auto& p) { return ManhattanDistance(get<0>(p), get<1>(p)); }));
    }

    Distance MaxPathDistance(const Positions& positions, const Map& m, DistancesCache& cache)
    {
        using namespace std::views;
        return std::ranges::max(
            positions | transform(
                            [&m, &cache](const auto& p) -> Distance
                            {
                                // Determine the length of the shortest path from p to its shelter
                                // but first look in our memoization cache.
                                auto it = cache.find(p);
                                if (it == end(cache))
                                {
                                    it = cache.emplace(p, ShortestDistanceToShelter(p, m)).first;
                                }
                                return it->second;
                            }));
    }

    Number ShortestCombination(const Map& m, const Positions& startingState, const Positions& endState)
    {
        assert(size(startingState) == size(endState));
        if (startingState == endState) return 0;

        std::priority_queue<PriorityPositions, std::vector<PriorityPositions>, CompareByCost> workList{
            CompareByCost{endState}, {{{0, EstimatedDistance(startingState, endState)}, startingState}}};

        std::map<Positions, Distance> history{{startingState, 0}};
        DistancesCache                cache;

        while (not workList.empty())
        {
            const auto [cost, state] = workList.top();
            PrintMap(m, state, history, cost[0], size(workList));
            workList.pop();
            for (const auto& [dx, dy] : neighbourOffsets)
            {
                const auto     newState = NewState(m, state, dx, dy);
                const Distance newDistance = cost[0] + 1;

                if (const auto [it, didInsert] = history.emplace(newState, newDistance);
                    didInsert or it->second > newDistance)
                {
                    // this is truly a new state or a state with lower distance
                    if (newState == endState)
                    {
                        PrintMap(m, newState, history, cost[0], size(workList), true);
                        return newDistance;
                    }
                    it->second = newDistance;
                    workList.emplace(std::array{newDistance, MaxPathDistance(newState, m, cache)}, newState);
                }
            }
        }

        return std::numeric_limits<Number>::max();
    }

    Number Solve(const Map& m)
    {
        const auto [robots, shelters] = Scan(m);
        Positions endState;
        for (const auto robotPosition : robots)
        {
            endState.push_back(FindShelter(m, robotPosition).first);
        }

        return ShortestCombination(m, robots, endState);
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
