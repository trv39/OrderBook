#pragma once

#include <cstddef>
#include <vector>

std::vector<double> glsma(const std::vector<double>& closes, std::size_t window, double sigma);
