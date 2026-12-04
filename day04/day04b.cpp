#include "../timer.h"

#include <fstream>
#include <iostream>
#include <ranges>
#include <string>

namespace
{
    using Count = std::uint32_t;

    bool TryFit(char& accumulator, char r)
    {
        if (r == '?') return true;
        if (accumulator == r) return true;
        if (accumulator != '?') return false;
        accumulator = r;
        return true;
    }

    bool TryFit(std::string& accumulator, const auto& chunk)
    {
        auto accIterator = begin(accumulator);
        for (auto c : chunk)
        {
            if (not TryFit(*accIterator++, c)) return false;
        }
        return true;
    }

    bool TryDivision(std::string_view barcode, Count chunkLength)
    {
        auto accumulator = std::string(chunkLength, '?');
        for (const auto& chunk : barcode | std::views::chunk(chunkLength))
        {
            if (not TryFit(accumulator, chunk)) return false;
        }
        return true;
    }

    Count InstructionCount(std::string_view barcode)
    {
        for (const auto chunkLength : std::views::iota(1u, size(barcode)))
        {
            if (TryDivision(barcode, chunkLength)) return chunkLength;
        }
        return size(barcode);
    }
} // namespace

int main()
{
    Timer         _;
    std::ifstream input{"input.txt"};
    std::string   line;

    std::string barcode;
    while (getline(input, line))
    {
        barcode += line;
    }

    std::cout << "minimum instructions needed: " << InstructionCount(barcode) << '\n';
}
