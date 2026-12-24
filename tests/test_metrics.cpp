#include "metrics.hpp"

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
    const std::vector<double> equity{100, 110, 99, 120};
    check(near(ob::total_return_percent(equity), 20.0), "total return");
    check(near(ob::max_drawdown_percent(equity), 10.0), "max drawdown");
    check(near(ob::sharpe_ratio(equity, 365.0), 8.543829383232), "sharpe matches python");
    check(std::isnan(ob::sharpe_ratio({100, 100, 100}, 365.0)), "no sharpe when equity never moves");

    bool threw = false;
    try {
        ob::total_return_percent({100});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    check(threw, "too few values are rejected");

    std::cout << "failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
