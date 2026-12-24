#pragma once

#include <vector>

namespace ob {

double total_return_percent(const std::vector<double>& equity);

double max_drawdown_percent(const std::vector<double>& equity);

double sharpe_ratio(const std::vector<double>& equity, double periods_per_year);

}
