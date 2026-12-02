#include "../timer.h"

#include <cassert>
#include <fstream>
#include <iostream>
#include <numeric>
#include <string>
#include <unordered_map>

int main()
{
    Timer          _;
    std::ifstream  input{"input.txt"};
    constexpr auto topCount = 3;

    std::unordered_map<int, size_t> inputCounts;
    std::string                     line;
    while (getline(input, line))
    {
        inputCounts[std::stoi(line)]++;
    }

    assert(inputCounts.size() >= topCount);

    std::vector<std::pair<int, size_t>> counts(inputCounts.begin(), inputCounts.end());
    partial_sort(
        counts.begin(),
        counts.begin() + topCount,
        counts.end(),
        [](const auto& a, const auto& b) { return a.second > b.second; });

    auto product = std::accumulate(
        counts.begin(), counts.begin() + topCount, 1, [](auto acc, const auto& p) { return acc * p.first; });

    std::cout << "product: " << product << '\n';
}
