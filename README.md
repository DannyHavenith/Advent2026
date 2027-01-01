My Advent of Code 2026 solutions
===============================

This repository contains my solutions for the Advent of Code 2026 programming
challenges. My personal goal is to write solutions with the lowest big-O time
complexity possible for each problem, with a secondary goal of writing the least
amount of code to achieve that.

The performance goal is mainly reached by avoiding brute-force solutions even if
the problems posed have small input sizes. I might abandon any of these goals if
I get desperate.

All solutions are written in C++20.

Timings
-------
These measurements are made on an AMD Ryzen 9 3900X processor, with default
CMake release compiler options, after repeatedly running the executables to warm
up disk caches. The timings include all file reads and parsing necessary to read
the input data.

Measurements so far:

| Day | Part | Duration |
|-----|------|----------|
| 1   | a    | 160us    |
| 1   | b    | 160us    |
| 2   | a    |  52us    |
| 2   | b    |  50us    |
| 3   | a    | 1.8ms    |
| 3   | b    | 6.9ms    |
| 4   | a    | 340us    |
| 4   | b    | 1.9ms    |
| 5   | a    |  60us    |
| 5   | b    |   3ms    |
| 6   | a    | 2.8us    |
| 6   | b    | 3.3ms    |
| 7   | a    | 900us    |
| 7   | b    |          |
| 8   | a    |  30us    |
| 8   | b    |  30us    |
| 9   | a    | 6.5ms    |
| 9   | b    |          |
| 10  | a    | 450us    |
| 10  | b    | 425ms    |
| 11  | a    | 230us    |
| 11  | b    | 1.7ms    |
| 12  | a    | 270ms    |

