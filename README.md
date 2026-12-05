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
These measurements are made on an AMD Ryzen 9 3900X processor, with compiler
optimizations to the max, after repeatedly running the executables to warm up
disk caches. The timings do include all file reads and parsing necessary to read
the input data. Measurements fluctuate by about +/-10us.

Measurements so far:

| Day | Part | Duration |
|-----|------|----------|
| 1   | a    | 160us    |
| 1   | b    | 160us    |
| 2   | a    |  52us    |
| 2   | b    |  50us    |
| 3   | a    |   2ms    |
| 3   | b    |   7ms    |
| 4   | a    | 340us    |
| 4   | b    |   2ms    |
| 5   | a    |  60us    |
| 5   | b    |   3ms    |


