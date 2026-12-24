#pragma once

#include <cstddef>
#include <vector>

struct BollingerBands {
    std::vector<double> middle;
    std::vector<double> upper;
    std::vector<double> lower;
};

BollingerBands bollinger(const std::vector<double>& closes, std::size_t window, double width);
