#include "../timer.h"

#include <print>
#include <ranges>
#include <regex>
#include <string>

namespace
{
}

int main()
{
    Timer _;

    // too lazy to read inputs from file, just hardcode.
    std::string      seed = "nhvfdcbj";
    constexpr size_t start = 1241;
    constexpr size_t length = 16;
    // std::string      seed = "abcde";
    // constexpr size_t start = 60;
    // constexpr size_t length = 8;
    constexpr auto minStringLength = start + length + 1;

    std::size_t append = 1;
    while (size(seed) < minStringLength)
    {
        const auto toBeAppended = std::string_view(seed).substr(append - 1, append) | std::views::reverse |
                                  std::ranges::to<std::string>();
        seed.append(toBeAppended);
        ++append;
    }

    std::println("Password: {}", seed.substr(start - 1, length));
}
