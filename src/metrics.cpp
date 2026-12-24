#include "metrics.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace ob {

namespace {

void require_equity(const std::vector<double>& equity, std::size_t minimum) {
    if (equity.size() < minimum) {
        throw std::invalid_argument("not enough equity values");
    }
    for (double value : equity) {
        if (!(value > 0.0)) {
            throw std::invalid_argument("equity must be above 0");
        }
    }
}

}

double total_return_percent(const std::vector<double>& equity) {
    require_equity(equity, 2);
    return (equity.back() / equity.front() - 1.0) * 100.0;
}

double max_drawdown_percent(const std::vector<double>& equity) {
    require_equity(equity, 1);
    double peak = equity.front();
    double worst = 0.0;
    for (double value : equity) {
        peak = std::max(peak, value);
        worst = std::max(worst, 1.0 - value / peak);
    }
    return worst * 100.0;
}

double sharpe_ratio(const std::vector<double>& equity, double periods_per_year) {
    require_equity(equity, 3);
    std::vector<double> returns;
    double sum = 0.0;
    for (std::size_t i = 1; i < equity.size(); ++i) {
        returns.push_back(equity[i] / equity[i - 1] - 1.0);
        sum += returns.back();
    }
    const double mean = sum / static_cast<double>(returns.size());
    double squares = 0.0;
    for (double r : returns) {
        squares += (r - mean) * (r - mean);
    }
    const double sd = std::sqrt(squares / static_cast<double>(returns.size() - 1));
    if (!(sd > 0.0)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    return mean / sd * std::sqrt(periods_per_year);
}

}
