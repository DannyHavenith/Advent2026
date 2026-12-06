#include "../timer.h"

#include <algorithm>
#include <cassert>
#include <flat_map>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <print>
#include <ranges>
#include <regex>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>

namespace
{
    using Node = std::uint16_t;
    using Degree = std::uint8_t;
    using NodeSet = std::set<Node>;
    struct Graph
    {
        std::flat_map<Degree, NodeSet> degrees;
        std::vector<NodeSet>           adjacencies;
    };

    void Add(Graph& g, Node n1, Node n2)
    {
        if (auto max = std::max(n1, n2); g.adjacencies.size() <= max)
        {
            g.adjacencies.resize(max + 1);
        }

        g.adjacencies[n1].insert(n2);
        g.adjacencies[n2].insert(n1);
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

    NodeSet Inward(Graph& g, const NodeSet& midCircle, const NodeSet& outerCircle)
    {
        using std::ranges::set_difference;
        using std::ranges::to;
        using std::views::join;
        using std::views::transform;

        const auto allConnected =
            midCircle | transform([&g](Node n) { return g.adjacencies[n]; }) | join | to<NodeSet>();

        NodeSet result1;
        set_difference(allConnected, midCircle, inserter(result1, end(result1)));

        NodeSet result2;
        set_difference(result1, outerCircle, inserter(result2, end(result2)));

        return result2;
    }

} // namespace

int main()
{
    Timer         _;
    std::ifstream input{"input.txt"};
    auto          graph = ReadGraph(input);

    auto    circle = graph.degrees[3];
    NodeSet outerCircle;

    while (size(circle) > 1)
    {
        auto innerCircle = Inward(graph, circle, outerCircle);
        outerCircle = std::move(circle);
        circle = std::move(innerCircle);
    }

    assert(not circle.empty());
    std::println("Mid Node: {}", *begin(circle));

    return 0;
}
