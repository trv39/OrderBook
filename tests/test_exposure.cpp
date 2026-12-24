#include "backtest.hpp"

#include <cmath>
#include <iostream>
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
    return std::fabs(a - b) < 1e-6;
}

ob::Candle flat(ob::Price price) {
    ob::Candle c;
    c.open = c.high = c.low = c.close = price;
    return c;
}

}

int main() {
    const ob::BacktestConfig config{10000.0, 0.0, 1};
    const std::vector<ob::Candle> days(4, flat(10000));
    ob::DaySignal none;
    ob::DaySignal half;
    half.buy_fraction = 0.5;

    auto r = ob::run_backtest(days, {none, half, half, half}, false, config);
    check(r.held.size() == 3 && r.exposure.size() == 3, "one entry per trading day");
    check(!r.held[0] && near(r.exposure[0], 0.0), "day without coins");
    check(r.held[1] && near(r.exposure[1], 0.5), "half invested day");
    check(r.held[2] && near(r.exposure[2], 0.0), "last day sale leaves nothing invested");

    ob::DaySignal quick = half;
    quick.upper = 11000.0;
    std::vector<ob::Candle> spike(3, flat(10000));
    spike[1].high = 12000;
    r = ob::run_backtest(spike, {quick, none, none}, false, config);
    check(r.held[0] && near(r.exposure[0], 0.0), "same day buy and sell counts as held, not invested");

    std::cout << "failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
