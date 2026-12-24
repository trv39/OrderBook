#include "bollinger.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

BollingerBands bollinger(const std::vector<double>& closes, std::size_t window, double width) {
    if (window < 2 || !(width > 0.0)) {
        throw std::invalid_argument("bollinger: window must be at least 2 and width above 0");
    }
    const std::vector<double> empty(closes.size(), std::numeric_limits<double>::quiet_NaN());
    BollingerBands bands{empty, empty, empty};
    for (std::size_t i = window - 1; i < closes.size(); ++i) {
        double sum = 0.0;
        for (std::size_t k = i + 1 - window; k <= i; ++k) {
            sum += closes[k];
        }
        const double mean = sum / static_cast<double>(window);
        double squares = 0.0;
        for (std::size_t k = i + 1 - window; k <= i; ++k) {
            squares += (closes[k] - mean) * (closes[k] - mean);
        }
        const double sd = std::sqrt(squares / static_cast<double>(window));
        bands.middle[i] = mean;
        bands.upper[i] = mean + width * sd;
        bands.lower[i] = mean - width * sd;
    }
    return bands;
}
