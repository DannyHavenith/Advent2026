#include "../timer.h"

#include <fstream>
#include <print>
#include <regex>
#include <string>
#include <unordered_map>

namespace
{
    using Label = std::string;
    using Position = std::array<int, 2>;
    using Positions = std::unordered_map<Label, Position>;

    struct Machine;

    using Function = std::function<Position(Machine&)>;
    using Functions = std::unordered_map<Label, Function>;

    struct Machine
    {
        Functions functions;
        Positions positions;
    };

    Position Fetch(Machine& m, const Label& l)
    {
        auto it = m.positions.find(l);
        if (it == end(m.positions))
        {
            it = m.positions.insert(std::pair{l, m.functions[l](m)}).first;
        }
        return it->second;
    }
} // namespace

int main()
{
    Timer         _;
    std::ifstream input{"input.txt"};
    std::string   line;

    const std::regex somePattern{
        // 1               2      3      4          5              6               7          8
        "(\\w+) is (?:at (\\d+),(\\d+)|([+-]\\d+),([+-]\\d+) from (\\w+)|between (\\w+) and (\\w+))"};
    std::smatch match;
    Machine     machine;

    while (getline(input, line) and std::regex_match(line, match, somePattern))
    {
        auto label = match[1].str();
        if (match[2].matched)
        {
            machine.positions[label] = {stoi(match[2]), stoi(match[3])};
        }
        else if (match[4].matched)
        {
            machine.functions[label] =
                [dx = stoi(match[4]), dy = stoi(match[5]), other = match[6].str()](Machine& m)
            {
                const auto [ox, oy] = Fetch(m, other);
                return Position{ox + dx, oy + dy};
            };
        }
        else
        {
            machine.functions[label] = [l1 = match[7].str(), l2 = match[8].str()](Machine& m)
            {
                const auto [x1, y1] = Fetch(m, l1);
                const auto [x2, y2] = Fetch(m, l2);
                return Position{(x1 + x2) / 2, (y1 + y2) / 2};
            };
        }
    }

    std::println("SHOVEL is at: {}", Fetch(machine, "SHOVEL"));
}
