#include "bollinger.hpp"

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
    const auto b = bollinger(closes, 5, 2.0);

    check(std::isnan(b.upper[3]) && !std::isnan(b.upper[4]), "bands start after enough closes");
    check(near(b.middle[4], 102.2) && near(b.middle[6], 104.2), "middle band matches python");
    check(near(b.upper[4], 105.640930106817) && near(b.upper[6], 108.830334761116), "upper band matches python");
    check(near(b.lower[4], 98.759069893183) && near(b.lower[6], 99.569665238884), "lower band matches python");

    const auto f = bollinger(std::vector<double>(6, 50.0), 5, 2.0);
    check(near(f.upper[5], 50.0) && near(f.lower[5], 50.0), "flat prices give zero width");

    std::vector<double> changed = closes;
    changed[6] = 9999.0;
    check(near(bollinger(changed, 5, 2.0).upper[5], b.upper[5]), "future closes do not change past bands");

    bool threw = false;
    try {
        bollinger(closes, 1, 2.0);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    check(threw, "window below 2 is rejected");

    std::cout << "failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
