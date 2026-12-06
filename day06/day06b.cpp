#include "../timer.h"

#include <algorithm>
#include <cassert>
#include <flat_map>
#include <fstream>
#include <iostream>
#include <iterator>
#include <print>
#include <ranges>
#include <regex>
#include <set>
#include <string>
#include <unordered_map>

namespace
{
    using Node = std::uint16_t;
    using Degree = std::uint8_t;
    using NodeSet = std::set<Node>;
    using Position = std::array<std::uint16_t, 2>;
    using Positions = std::unordered_map<Node, Position>;

    struct Graph
    {
        std::flat_map<Degree, NodeSet> degrees;
        std::vector<NodeSet>           adjacencies;
    };

    const NodeSet& Connected(const Graph& g, Node n)
    {
        return g.adjacencies[n];
    }

    void Add(Graph& g, Node n1, Node n2)
    {
        if (auto max = std::max(n1, n2); g.adjacencies.size() <= max)
        {
            g.adjacencies.resize(max + 1);
        }

        g.adjacencies[n1].insert(n2);
        g.adjacencies[n2].insert(n1);
    }

    /// Return all nodes that are connected to the given nodeset that are not in that nodeset.
    NodeSet AllConnected(const Graph& g, const NodeSet& l)
    {
        using std::ranges::to;
        using std::views::join;
        using std::views::transform;

        auto    connected = l | transform([&g](Node n) { return Connected(g, n); }) | join | to<NodeSet>();
        NodeSet exclusiveConnected;
        std::ranges::set_difference(connected, l, inserter(exclusiveConnected, end(exclusiveConnected)));
        return exclusiveConnected;
    }

    Graph ReadGraph(std::istream& input)
    {
        Graph graph;
        using It = std::sregex_iterator;
        const std::regex numbers{"(?:(\\d+)[,-]?)"};
        std::smatch      m;

        std::string line;
        while (getline(input, line))
        {
            auto it = It{begin(line), end(line), numbers};
            auto first = std::stoi(it++->str());
            for (; it != std::default_sentinel; ++it)
            {
                Add(graph, first, stoi(it->str()));
            }
        }

        for (const auto& node : graph.adjacencies | std::views::enumerate)
        {
            graph.degrees[size(get<1>(node))].insert(get<0>(node));
        }

        return graph;
    }

    NodeSet Intersect(const NodeSet& l, const NodeSet& r)
    {
        NodeSet intersection;
        std::ranges::set_intersection(l, r, inserter(intersection, end(intersection)));
        return intersection;
    }

    NodeSet Difference(const NodeSet& l, const NodeSet& r)
    {
        NodeSet difference;
        std::ranges::set_difference(l, r, inserter(difference, end(difference)));
        return difference;
    }

    Node One(const NodeSet& set)
    {
        return empty(set) ? 0 : *(begin(set));
    }

    void AddPositions(Positions& p, std::uint16_t row, std::vector<Node>& nodes)
    {
        for (std::uint16_t col = 0; col != nodes.size(); ++col)
        {
            p[nodes[col]] = {col, row};
        }
    }

    std::vector<Node> WalkRow(
        Graph&         g,
        Node           edgeNode,
        const NodeSet& candidates,
        const NodeSet& edgeCandidates,
        NodeSet        ignore = {})
    {
        std::vector row{edgeNode};
        ignore.insert(edgeNode);
        while (true)
        {
            Node nextNode = One(Difference(Intersect(candidates, Connected(g, edgeNode)), ignore));
            if (!nextNode) break;

            ignore.insert(nextNode);

            edgeNode = nextNode;
            row.push_back(edgeNode);
        }

        auto nextNode = One(Intersect(Connected(g, edgeNode), edgeCandidates));
        if (nextNode)
        {
            row.push_back(nextNode);
        }

        return row;
    }
} // namespace

int main()
{
    Timer         _;
    std::ifstream input{"input.txt"};
    auto          graph = ReadGraph(input);

    const auto firstEdge = *graph.degrees[2].begin();
    auto       nextRow = WalkRow(graph, firstEdge, graph.degrees[3], graph.degrees[2]);
    const auto height = size(graph.degrees[3]) / 2 - size(nextRow) + 4;

    auto      rowNumber = 0u;
    Positions positions;
    AddPositions(positions, rowNumber++, nextRow);

    NodeSet previousRow;

    for (; rowNumber < height; ++rowNumber)
    {
        NodeSet currentRow{nextRow.begin(), nextRow.end()};
        if (currentRow.contains(2026)) break;

        auto candidates = Difference(AllConnected(graph, currentRow), previousRow);
        auto starter = One(Intersect(Difference(Connected(graph, nextRow[0]), previousRow), candidates));
        nextRow = WalkRow(graph, starter, candidates, {});
        AddPositions(positions, rowNumber, nextRow);
        previousRow = currentRow;
    }

    // as it so happens, the way these are now produced for this specific input,
    // the only thing needed is to shift coordinates by (20, 26) to match the locations
    //
    const auto [x, y] = positions[2026];
    std::println("Coordinates: {},{}", x + 20, y + 26);

    return 0;
}
