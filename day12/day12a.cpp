#include "../timer.h"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <limits>
#include <print>
#include <ranges>
#include <regex>
#include <set>
#include <string>
#include <unordered_map>

namespace
{
    using Row = std::string;
    using Map = std::vector<Row>;
    using Position = std::array<uint8_t, 2>;
    using Direction = std::array<int8_t, 2>;

    // up, right, down, left
    constexpr std::array<Direction, 4> directions{{{-1, 0}, {0, 1}, {1, 0}, {0, -1}}};

    // sides of a block
    using Side = std::uint8_t;
    constexpr Side       top = 0;
    constexpr Side       right = 1;
    constexpr Side       bottom = 2;
    constexpr Side       left = 3;
    constexpr Side       noSide = 4;
    constexpr std::array allSides{top, right, bottom, left};

    // offset from corer in wall of an entrance/exit
    using Offset = std::size_t;
    // maze distance
    using Distance = std::size_t;

    // A segment (square) of a maze is represented by all 'gates' or openings at
    // the boundary and the gates that they are connected to, annotated with
    // distance. Each gate has a side (top, bottom, left, right) and an offset.
    // The smallest segments are the 'mundane maps' which are 19x19 and have
    // gates at offset 9.
    //
    // If gates are not connected to other gates, they don't appear in the data
    // structure.
    //
    // Larger segments can be constructed from smaller segments by 'fusing'
    // them, which leads to a new set of connected gates.
    //
    // Side -> Offset -> Side -> Offset -> Distance
    using Connections = std::array<std::map<Offset, std::array<std::map<Offset, Distance>, 4>>, 4>;
    using Depth = std::uint8_t; // recursive map depth, 0 == mundane maps, higher numbers is bigger maps
    using MapName = char;
    using DeploymentKey = std::pair<MapName, Depth>; // used for memoization
    using MemoizationCache = std::map<DeploymentKey, Connections>;
    struct RoomMaps
    {
        Map         recursive;
        Connections mundane;
    };
    using Maps = std::unordered_map<MapName, RoomMaps>;

    std::pair<Side, Offset> PosToSideOffset(const uint8_t mapHeight, const uint8_t mapWidth, Position pos)
    {
        const auto& [row, col] = pos;
        if (row == 0) return {top, col};
        if (col == 0) return {left, row};
        if (row == mapHeight - 1) return {bottom, col};
        if (col == mapWidth - 1) return {right, row};
        return {noSide, 0};
    }

    Position& operator+=(Position& l, Direction r)
    {
        l[0] += r[0];
        l[1] += r[1];
        return l;
    }

    Position operator+(Position l, Direction r)
    {
        l += r;
        return l;
    }

    char At(const Map& m, Position pos)
    {
        return m[pos[0]][pos[1]];
    }

    char& At(Map& m, Position pos)
    {
        return m[pos[0]][pos[1]];
    }

    Position MoveInward(Position start, std::uint8_t height)
    {
        const auto& [row, col] = start;
        if (row == 0) return start + Direction{1, 0};
        if (col == 0) return start + Direction{0, 1};
        if (row == height - 1) return start + Direction{-1, 0};
        return start + Direction{0, -1};
    }

    void Search(Map m, Position start, Connections& connections)
    {
        assert(not m.empty());
        const auto height = size(m);
        const auto width = size(m[0]);

        using PosDistance = std::pair<Position, Distance>;
        At(m, start) = 'o';
        const auto inwardPosition = MoveInward(start, height);
        if (At(m, inwardPosition) != '.') return;

        std::deque<PosDistance> workList{{MoveInward(start, height), 1}};
        const auto [startSide, startOffset] = PosToSideOffset(height, width, start);

        At(m, start) = 'o';
        while (not workList.empty())
        {
            const auto [current, distance] = workList.front();
            workList.pop_front();
            for (const auto& dir : directions)
            {
                const Position neighbour = current + dir;
                if (At(m, neighbour) == '.')
                {
                    if (const auto [side, offset] = PosToSideOffset(height, width, neighbour); side != noSide)
                    {
                        connections[startSide][startOffset][side][offset] = distance + 1;
                    }
                    else
                    {
                        workList.emplace_back(neighbour, distance + 1);
                    }

                    At(m, neighbour) = 'o';
                }
            }
        }
    }

    void Scan(const Map& m, Position edge, Direction dir, size_t count, Connections& result)
    {
        while (count--)
        {
            if (At(m, edge) == '.')
            {
                Search(m, edge, result);
            }
            edge += dir;
        }
    }

    // convert from (mundane) map to a connections data structure.
    Connections MapConnections(const Map& m)
    {
        Connections result;
        assert(not m.empty());

        const uint8_t height = size(m);
        const uint8_t width = size(m[0]);

        // scan all 4 sides for entrances and find their connections.
        Scan(m, {0, 1}, {0, 1}, width - 2, result);
        Scan(m, {1, 0}, {1, 0}, height - 2, result);
        Scan(m, {1, static_cast<uint8_t>(width - 1)}, {1, 0}, height - 2, result);
        Scan(m, {static_cast<uint8_t>(height - 1), 1}, {0, 1}, width - 2, result);

        return result;
    }

    Side Opposite(Side in)
    {
        return (in + 2) % 4;
    }

    struct FuseWork
    {
        enum FirstOrSecond
        {
            First,
            Second
        } whichStart;

        Side             sideStart;
        Offset           offsetStart;
        FirstOrSecond    whichCurrent;
        Side             sideCurrent;
        Offset           offsetCurrent;
        Distance         distanceSoFar{};
        std::set<Offset> portsUsed;
    };

    FuseWork::FirstOrSecond Other(FuseWork::FirstOrSecond in)
    {
        return (in == FuseWork::First) ? FuseWork::Second : FuseWork::First;
    }

    auto AllSidesBut(Side side)
    {
        return allSides | std::views::filter([side](const auto candidate) { return candidate != side; });
    }

    Offset ApplyOffset(Offset offset, Side side, Side nonOffsetSide1, Side nonOffsetSide2)
    {
        return (side != nonOffsetSide1 and side != nonOffsetSide2) ? offset : 0;
    }

    void ReplaceIfShorter(Distance& distance, Distance newDistance)
    {
        if (distance == 0 or distance > newDistance)
        {
            distance = newDistance;
        }
    }

    void AddConnectionIfShorter(
        Connections& c,
        Side         sideFrom,
        Offset       offsetFrom,
        Side         sideTo,
        Offset       offsetTo,
        Distance     distance)
    {
        ReplaceIfShorter(c[sideFrom][offsetFrom][sideTo][offsetTo], distance);
        ReplaceIfShorter(c[sideTo][offsetTo][sideFrom][offsetFrom], distance);
    }

    // Fuse two blocks (maps, map fragments)
    Connections Fuse(
        const Connections& first,
        const Connections& second,
        const Side         connectingSideFirst,
        size_t             sizeFirst)
    {
        Connections result;
        const auto  connectingSideSecond = Opposite(connectingSideFirst);

        // ports are all gates that match up on the connecting sides.
        std::set<Offset> ports;
        std::ranges::set_intersection(
            first[connectingSideFirst] | std::views::keys,
            second[connectingSideSecond] | std::views::keys,
            std::inserter(ports, end(ports)));

        std::deque<FuseWork> workList;

        // Fill worklist with external gates from both segments
        for (const auto side : allSides)
        {
            if (side != connectingSideFirst)
            {
                for (const auto& [offset, connections] : first[side])
                {
                    workList.push_back({FuseWork::First, side, offset, FuseWork::First, side, offset, 0});
                }
            }

            if (side != connectingSideSecond)
            {
                for (const auto& [offset, connections] : second[side])
                {
                    workList.push_back({FuseWork::Second, side, offset, FuseWork::Second, side, offset, 0});
                }
            }
        }

        while (not workList.empty())
        {
            const auto currentStep = workList.front();
            workList.pop_front();
            const auto& block = currentStep.whichCurrent == FuseWork::First ? first : second;
            const auto  connectingSide =
                currentStep.whichCurrent == FuseWork::First ? connectingSideFirst : connectingSideSecond;
            const auto startOffset = currentStep.whichStart == FuseWork::First ? 0 : sizeFirst;
            const auto currentOffset = currentStep.whichCurrent == FuseWork::First ? 0 : sizeFirst;

            const auto& connections = block[currentStep.sideCurrent].at(currentStep.offsetCurrent);

            // handle all sides that the current port is connected with, except
            // for the side that borders the other block.
            for (const auto side : AllSidesBut(connectingSide))
            {
                for (const auto& [offset, distance] : connections[side])
                {
                    AddConnectionIfShorter(
                        result,
                        currentStep.sideStart,
                        currentStep.offsetStart +
                            ApplyOffset(
                                startOffset, currentStep.sideStart, connectingSideFirst, connectingSideSecond),
                        side,
                        offset + ApplyOffset(currentOffset, side, connectingSideFirst, connectingSideSecond),
                        currentStep.distanceSoFar + distance);
                }
            }

            // handle connections from the current port with the border side.
            // This requires further handling in a next iteration.
            for (const auto& [offset, distance] : connections[connectingSide])

            {
                if (ports.contains(offset) and
                    (currentStep.sideCurrent != connectingSide or not currentStep.portsUsed.contains(offset)))
                {
                    FuseWork nextStep{
                        .whichStart = currentStep.whichStart,
                        .sideStart = currentStep.sideStart,
                        .offsetStart = currentStep.offsetStart,
                        .whichCurrent = Other(currentStep.whichCurrent),
                        .sideCurrent = Opposite(connectingSide),
                        .offsetCurrent = offset,
                        .distanceSoFar = currentStep.distanceSoFar + distance + 1,
                        .portsUsed = currentStep.portsUsed};

                    if (currentStep.sideCurrent == connectingSide)
                    {
                        nextStep.portsUsed.insert(offset);
                    }
                    workList.push_back(nextStep);
                }
            }
        }
        return result;
    }

    Connections BuildMap(MemoizationCache& cache, const Maps& maps, const Map& map, Depth depth);
    Connections GetConnections(MemoizationCache& cache, const Maps& maps, DeploymentKey mapKey)
    {
        if (mapKey.second == 0)
        {
            return maps.at(mapKey.first).mundane;
        }

        auto it = cache.find(mapKey);
        if (it == cache.end())
        {
            it =
                cache.emplace(mapKey, BuildMap(cache, maps, maps.at(mapKey.first).recursive, mapKey.second)).first;
        }
        return it->second;
    }

    std::size_t Pow(std::size_t base, uint8_t exp)
    {
        if (exp == 0) return 1;
        if (exp == 1) return base;
        const auto half = Pow(base, exp / 2);
        return half * half * ((exp % 2) ? base : 1);
    }

    Connections FuseLine(MemoizationCache& cache, const Maps& maps, std::string_view line, Depth depth)
    {
        assert(depth > 0);
        auto       accumulated = GetConnections(cache, maps, {line[0], depth - 1});
        const auto blockSize = Pow(size(line), depth);
        auto       leftSize = blockSize;
        for (const auto rightCell : line | std::views::drop(1))
        {
            accumulated = Fuse(accumulated, GetConnections(cache, maps, {rightCell, depth - 1}), right, leftSize);
            leftSize += blockSize;
        }
        return accumulated;
    }

    Connections BuildMap(MemoizationCache& cache, const Maps& maps, const Map& map, Depth depth)
    {
        assert(not map.empty());
        assert(depth > 0);
        auto       accumulated = FuseLine(cache, maps, map[0], depth);
        const auto blockSize = Pow(size(map), depth);
        auto       topSize = blockSize;

        for (const auto& rightLine : map | std::views::drop(1))
        {
            accumulated = Fuse(accumulated, FuseLine(cache, maps, rightLine, depth), bottom, topSize);
            topSize += blockSize;
        }
        return accumulated;
    }

} // namespace

int main()
{
    Timer         _;
    std::ifstream input{"input.txt"};
    std::string   line;

    const std::regex roomStartPattern{"Room \"(.)\":"};
    std::smatch      match;

    Maps maps;
    while (getline(input, line) and std::regex_match(line, match, roomStartPattern))
    {
        RoomMaps   newRoom;
        Map        mundaneMap;
        const auto name = *match[1].first;
        getline(input, line); // ignore empty line

        while (getline(input, line) and not line.empty())
        {
            newRoom.recursive.push_back(line);
        }

        while (getline(input, line) and not line.empty())
        {
            mundaneMap.push_back(line);
        }

        newRoom.mundane = MapConnections(mundaneMap);
        getline(input, line);

        maps.emplace(name, std::move(newRoom));
    }

    MemoizationCache cache;
    auto             connections = GetConnections(cache, maps, {'T', 9});

    auto minDistance = std::numeric_limits<Distance>::max();
    for (const auto& [offset, destinations] : connections[left])
    {
        for (const auto& [rightOffset, distance] : destinations[right])
        {
            if (distance < minDistance)
            {
                minDistance = distance;
            }
        }
    }

    std::println("min distance: {}", minDistance);
}
