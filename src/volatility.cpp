#include "volatility.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

namespace {

double mean_of(const std::vector<double>& v, std::size_t end, std::size_t n) {
    double sum = 0.0;
    for (std::size_t k = end + 1 - n; k <= end; ++k) {
        sum += v[k];
    }
    return sum / static_cast<double>(n);
}

double stdev_of(const std::vector<double>& v, std::size_t end, std::size_t n) {
    const double m = mean_of(v, end, n);
    double sum = 0.0;
    for (std::size_t k = end + 1 - n; k <= end; ++k) {
        sum += (v[k] - m) * (v[k] - m);
    }
    return std::sqrt(sum / static_cast<double>(n - 1));
}

}

std::vector<double> daily_volatility(const std::vector<double>& closes, std::size_t window) {
    if (window < 2) {
        throw std::invalid_argument("daily_volatility: window must be at least 2");
    }
    for (double c : closes) {
        if (!(c > 0.0)) {
            throw std::invalid_argument("daily_volatility: closes must be above 0");
        }
    }
    const double nan = std::numeric_limits<double>::quiet_NaN();
    std::vector<double> returns(closes.size(), nan);
    for (std::size_t i = 1; i < closes.size(); ++i) {
        returns[i] = closes[i] / closes[i - 1] - 1.0;
    }
    std::vector<double> out(closes.size(), nan);
    for (std::size_t i = window; i < closes.size(); ++i) {
        out[i] = stdev_of(returns, i, window);
    }
    return out;
}

std::vector<double> volatility_zscore(const std::vector<double>& closes, std::size_t vol_window, std::size_t z_window) {
    if (z_window < 2) {
        throw std::invalid_argument("volatility_zscore: z window must be at least 2");
    }
    const std::vector<double> vol = daily_volatility(closes, vol_window);
    std::vector<double> out(closes.size(), std::numeric_limits<double>::quiet_NaN());
    for (std::size_t i = vol_window + z_window - 1; i < closes.size(); ++i) {
        const double sd = stdev_of(vol, i, z_window);
        if (sd > 0.0) {
            out[i] = (vol[i] - mean_of(vol, i, z_window)) / sd;
        }
    }
    return out;
}
