#pragma once

#include <cstddef>
#include <vector>

std::vector<double> daily_volatility(const std::vector<double>& closes, std::size_t window);

std::vector<double> volatility_zscore(const std::vector<double>& closes, std::size_t vol_window, std::size_t z_window);
