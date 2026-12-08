#include "../timer.h"

#include <cmath>
#include <print>
#include <ranges>
#include <regex>
#include <string>

namespace
{
    using Index = std::uint64_t;
    std::string CreateSeedString(std::string seed, std::size_t minStringLength)
    {
        std::size_t append = 1;
        while (size(seed) < minStringLength)
        {
            const auto toBeAppended = std::string_view(seed).substr(append - 1, append) | std::views::reverse |
                                      std::ranges::to<std::string>();
            seed.append(toBeAppended);
            ++append;
        }
        return seed;
    }

    std::array<Index, 2> GroupOf(Index in)
    {
        // The long generated string (after removing the first seed characters)
        // is a concatenation of groups of characters that are of sizes 1, 2, 3,
        // 4, 5, 6, etc. If the first group is group number 0 (of size 1), and
        // the second group is group number 1 (of size 2) then the first
        // location of group number n is (n * (n + 1)) / 2.
        //
        // Inversely, the group number of the character at index p is:
        //
        //     floor(sqrt(1 + 8 * p) - 1) / 2)
        //
        // This function returns the group number of postion p and the position
        // of the start of the next group.
        const Index n = static_cast<Index>((std::sqrt(1 + 8 * in) - 1) / 2);
        return {n, ((n + 2) * (n + 1)) / 2};
    }
} // namespace

int main()
{
    Timer             _;
    constexpr auto    offset = 100'000'000'000'000ull;
    std::string       seed = "nhvfdcbj";
    constexpr size_t  start = 1241 + offset;
    constexpr size_t  length = 16;
    const auto        seedSize = size(seed);
    const std::string expandedSeed = CreateSeedString(seed, 100).substr(size(seed));
    std::string       result;

    for (auto count = 0u; count < length; ++count)
    {
        auto current = start - seedSize - 1 + count;
        while (current >= size(expandedSeed))
        {
            const auto [index, groupEnd] = GroupOf(current);
            current = groupEnd - 1 - current + index - seedSize;
        }
        result = result + expandedSeed.substr(current, 1);
    }

    std::println("password is '{}'", result);
}
