#include "backtest.hpp"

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
    return std::fabs(a - b) < 1e-4;
}

}

int main() {
    ob::Candle day;
    day.open = day.high = day.low = day.close = 10000;
    const std::vector<ob::Candle> days(3, day);
    ob::DaySignal full;
    full.buy_fraction = 1.0;
    const std::vector<ob::DaySignal> signals(3, full);

    ob::BacktestConfig config;
    config.fee_rate = 0.0;
    config.first_day = 1;
    check(near(ob::run_backtest(days, signals, false, config).equity.back(), 10000.0), "no slippage by default");

    config.slippage_rate = 0.001;
    const auto result = ob::run_backtest(days, signals, false, config);
    check(near(result.equity.back(), 9980.01998), "buys higher and sells lower");

    bool threw = false;
    config.slippage_rate = -0.001;
    try {
        ob::run_backtest(days, signals, false, config);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    check(threw, "negative slippage is rejected");

    std::cout << "failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
