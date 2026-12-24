#include "volatility.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& name) {
    std::cout << (ok ? "PASS " : "FAIL ") << name << '\n';
    if (!ok) {
        ++failures;
    }
}

bool near(double a, double b) {
    return std::fabs(a - b) < 1e-9;
}

}

int main() {
    const std::vector<double> closes{100, 102, 101, 105, 103, 108, 104};
    const auto vol = daily_volatility(closes, 3);
    const auto z = volatility_zscore(closes, 3, 3);

    check(std::isnan(vol[2]) && !std::isnan(vol[3]), "volatility starts after enough returns");
    check(std::isnan(z[4]) && !std::isnan(z[5]), "z-score starts after enough volatility values");
    check(near(vol[5], 0.036716280429) && near(vol[6], 0.045122545825), "volatility matches python");
    check(near(z[5], 0.956021174032) && near(z[6], 1.069116193209), "z-score matches python");

    const std::vector<double> flat(10, 50.0);
    check(std::isnan(volatility_zscore(flat, 3, 3)[9]), "no z-score when volatility never changes");

    std::vector<double> longer(150);
    for (std::size_t i = 0; i < longer.size(); ++i) {
        longer[i] = 100.0 + static_cast<double>((i * i) % 17);
    }
    const auto full = volatility_zscore(longer, 20, 100);
    check(std::isnan(full[118]) && !std::isnan(full[119]), "first z-score is on day 120");

    bool threw = false;
    try {
        daily_volatility({100.0, 0.0, 101.0}, 2);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    check(threw, "zero price is rejected");

    std::cout << "failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
