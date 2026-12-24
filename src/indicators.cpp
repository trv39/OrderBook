#include "indicators.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

std::vector<double> glsma(const std::vector<double>& closes, std::size_t window, double sigma) {
    if (window < 2 || !(sigma > 0.0)) {
        throw std::invalid_argument("glsma: window must be at least 2 and sigma above 0");
    }
    std::vector<double> out(closes.size(), std::numeric_limits<double>::quiet_NaN());
    for (std::size_t i = window - 1; i < closes.size(); ++i) {
        double sw = 0.0, sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0;
        for (std::size_t d = 0; d < window; ++d) {
            const double z = static_cast<double>(d) / sigma;
            const double w = std::exp(-0.5 * z * z);
            const double x = -static_cast<double>(d);
            const double y = closes[i - d];
            sw += w;
            sx += w * x;
            sy += w * y;
            sxx += w * x * x;
            sxy += w * x * y;
        }
        const double slope = (sw * sxy - sx * sy) / (sw * sxx - sx * sx);
        out[i] = (sy - slope * sx) / sw;
    }
    return out;
}
