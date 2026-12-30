#include "../timer.h"

#include <bit>
#include <cassert>
#include <deque>
#include <fstream>
#include <iostream>
#include <print>
#include <regex>
#include <string>
#include <unordered_map>

namespace
{
    using Cell = std::uint8_t;
    using CellMask = Cell;
    using Row = std::deque<Cell>;
    using Board = std::deque<Row>;
    using Cost = std::uint64_t;

    // The bits in each cell have the following meaning (reading left to right):
    // 7 - top blocked
    // 6 - bottom blocked
    // 5 - left blocked
    // 4 - right blocked
    // 3 - top connected
    // 2 - bottom connected
    // 1 - left connected
    // 0 - right connected

    constexpr Cell blocker = 0b1111'0000;
    constexpr Cell blockMask = 0b1111'0000;
    constexpr Cell connectionsMask = 0b0000'1111;

    Row StringToRow(std::string_view line)
    {
        const std::unordered_map<char, Cell> legend{
            {'#', 0b1111'0000},
            {'.', 0b0000'0000},
            {'|', 0b0011'1100},
            {'-', 0b1100'0011},
            {'F', 0b1010'0101},
            {'7', 0b1001'0110},
            {'L', 0b0110'1001},
            {'J', 0b0101'1010}};

        return line | std::views::transform([&legend](char c) { return legend.at(c); }) | std::ranges::to<Row>();
    };

    char CellToChar(Cell cell)
    {
        const std::unordered_map<Cell, char> legend{
            {0b1111'0000, '#'},
            {0b0000'0000, '.'},
            {0b0011'1100, '|'},
            {0b1100'0011, '-'},
            {0b1010'0101, 'F'},
            {0b1001'0110, '7'},
            {0b0110'1001, 'L'},
            {0b0101'1010, 'J'}};
        return legend.contains(cell) ? legend.at(cell) : '?';
    }

    Cost CellCost(Cell cell)
    {
        const std::unordered_map<Cell, Cost> legend{
            {0b0011'1100, 2},
            {0b1100'0011, 3},
            {0b1010'0101, 5},
            {0b1001'0110, 7},
            {0b0110'1001, 11},
            {0b0101'1010, 13}};

        return legend.contains(cell) ? legend.at(cell) : 0;
    }

    Cost BoardCost(const Board& b)
    {
        Cost total = 0;
        for (auto row = 1u; row < size(b) - 1; ++row)
        {
            for (auto col = 1u; col < size(b[0]); ++col)
            {
                total += (row + 1000 * (col - 1)) * CellCost(b[row][col]);
            }
        }
        return total;
    }

    [[maybe_unused]] void PrintBoard(const Board& b)
    {
        for (const auto& row : b)
        {
            for (const auto& cell : row)
            {
                std::cout << CellToChar(cell);
            }
            std::cout << '\n';
        }
    }

    void CloseEdges(Board& b)
    {
        for (auto& row : b)
        {
            row.push_back(blocker);
            row.push_front(blocker);
        }
        b.push_front(Row(size(b[0]), blocker));
        b.push_back(Row(size(b[0]), blocker));
    }

    Board ReadBoard(std::istream& input)
    {
        Board       result;
        std::string line;
        while (getline(input, line))
        {
            result.push_back(StringToRow(line));
        }
        assert(not result.empty());
        CloseEdges(result);
        return result;
    }

    bool Affect(Cell& cell, Cell neighbour, CellMask cellRelation, CellMask neighbourRelation)
    {
        auto       oldCell = cell;
        const auto cellBlockRelation = cellRelation & blockMask;
        const auto cellConnRelation = cellRelation & connectionsMask;
        const auto neighbourBlockRelation = neighbourRelation & blockMask;
        const auto neighbourConnRelation = neighbourRelation & connectionsMask;

        if (neighbour & neighbourBlockRelation) cell |= cellBlockRelation;
        if (neighbour & neighbourConnRelation) cell |= cellConnRelation;

        if (cell == oldCell) return false;

        if (std::popcount(static_cast<Cell>(cell & blockMask)) == 2)
        {
            // if two blockages are known, we know the connections
            cell |= (~(cell >> 4)) & connectionsMask;
        }
        else if (std::popcount(static_cast<Cell>(cell & connectionsMask)) == 2)
        {
            // if two directions are known, we know the blockages
            cell |= (~(cell << 4)) & blockMask;
        }

        return true;
    }

    bool IsUndetermined(Cell cell)
    {
        return (((cell & blockMask) >> 4) ^ (cell & connectionsMask)) != 0b1111;
    }

    Board& ConnectBoard(Board& board)
    {
        const auto rowCount = size(board);
        const auto colCount = size(board[0]);

        bool changed = true;
        while (changed)
        {
            changed = false;
            for (auto row = 1u; row < rowCount - 1; ++row)
            {
                for (auto col = 1u; col < colCount - 1; ++col)
                {
                    Cell& cell = board[row][col];

                    // if a cell isn't fully determined yet...
                    if (IsUndetermined(cell))
                    {
                        constexpr std::array<std::tuple<int, int, Cell, Cell>, 4> directions{
                            {{-1, +0, 0b0100'0100, 0b1000'1000},
                             {+1, +0, 0b1000'1000, 0b0100'0100},
                             {+0, -1, 0b0001'0001, 0b0010'0010},
                             {+0, +1, 0b0010'0010, 0b0001'0001}}};
                        for (auto [rowOffset, colOffset, neighbourRelation, selfRelation] : directions)
                        {
                            if (Affect(
                                    cell,
                                    board[row + rowOffset][col + colOffset],
                                    selfRelation,
                                    neighbourRelation))
                            {
                                changed = true;
                            }
                        }
                    }
                }
            }
        }

        return board;
    }
} // namespace

int main()
{
    Timer         _;
    std::ifstream input{"input.txt"};

    auto board = ReadBoard(input);
    ConnectBoard(board);
    std::println("Board cost: {}", BoardCost(board));
}
