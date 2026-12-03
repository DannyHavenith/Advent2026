#include "../timer.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <string>

namespace
{
    using Position = std::uint8_t;
    using Positions = std::vector<Position>;
    using Count = std::uint16_t;
    using Pair = std::array<Position, 2>;
    using RowExpectations = std::set<Pair>;
    using Expectations = std::map<Position, RowExpectations>;

    Count CountHits(const RowExpectations& ex, const Positions& earlier, Position col)
    {
        return std::count_if(begin(earlier), end(earlier), [col, &ex](auto e) { return ex.contains({e, col}); });
    }

    void AddExpectations(Expectations& ex, Position row, Position col, const std::vector<Position>& earlier)
    {
        if (earlier.empty()) return;

        for (const auto e : earlier)
        {
            const auto diff = col - e;
            const auto eRow = row + diff;
            ex[eRow].insert({e, col});
        }
    }
} // namespace

int main()
{
    Timer         _;
    std::ifstream input{"input.txt"};
    std::string   line;

    Expectations expectations;
    std::size_t  squares = 0;
    Position     row = 0;
    while (getline(input, line))
    {
        Positions thisRow;

        for (Position col = 0; col < line.size(); ++col)
        {
            if (line[col] == '#')
            {
                AddExpectations(expectations, row, col, thisRow);
                squares += CountHits(expectations[row], thisRow, col);
                thisRow.push_back(col);
            }
        }
        ++row;
    }

    std::cout << "squares: " << squares << '\n';
}
