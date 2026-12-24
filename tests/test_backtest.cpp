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

ob::Candle candle(ob::Price open, ob::Price high, ob::Price low, ob::Price close) {
    ob::Candle c;
    c.open = open;
    c.high = high;
    c.low = low;
    c.close = close;
    return c;
}

ob::Candle flat(ob::Price price) {
    return candle(price, price, price, price);
}

ob::DaySignal signal(double fraction, double upper, double lower) {
    ob::DaySignal s;
    s.buy_fraction = fraction;
    s.upper = upper;
    s.lower = lower;
    return s;
}

}

int main() {
    const ob::BacktestConfig config{10000.0, 0.0, 1};
    const auto banded = signal(1.0, 11000.0, 9000.0);
    ob::DaySignal open_ended;
    open_ended.buy_fraction = 1.0;

    auto r = ob::run_backtest({flat(10000), candle(10000, 12000, 9900, 10000), flat(10000)},
                              {banded, signal(0.0, 11000.0, 9000.0), signal(0.0, 11000.0, 9000.0)}, true, config);
    check(r.buys == 1 && r.sells == 1 && near(r.equity.back(), 11000.0), "take profit on the buy day");

    r = ob::run_backtest({flat(10000), candle(10000, 12000, 8000, 10000)}, {banded, banded}, true, config);
    check(near(r.equity.back(), 9000.0), "both bands hit means stop loss first");

    r = ob::run_backtest({flat(10000), flat(10000), flat(8000)}, {banded, banded, banded}, true, config);
    check(r.sells == 1 && near(r.equity.back(), 8000.0), "gap below the band sells at the open");

    r = ob::run_backtest({flat(10000), flat(11500)}, {banded, banded}, true, config);
    check(r.buys == 0 && near(r.equity.back(), 10000.0), "no buy when the open is outside the bands");

    std::vector<ob::Candle> crash{flat(10000), candle(10000, 10000, 7900, 7900)};
    crash.resize(32, flat(7800));
    std::vector<ob::DaySignal> signals(crash.size(), open_ended);
    r = ob::run_backtest(crash, signals, true, config);
    check(r.buys == 1 && r.sells == 1 && near(r.equity.back(), 7800.0), "20 percent drawdown sells and pauses");

    crash.resize(34, flat(7800));
    signals.resize(34, open_ended);
    r = ob::run_backtest(crash, signals, true, config);
    check(r.buys == 2, "buying restarts after 30 days");

    r = ob::run_backtest({flat(10000), candle(10000, 10000, 8900, 8900), candle(8900, 8900, 8800, 8800),
                          candle(8800, 9680, 8800, 9680)},
                         {open_ended, signal(1.0, 20000.0, 8800.0), open_ended, open_ended}, true, config);
    check(r.buys == 2 && near(r.equity.back(), 9240.0), "10 percent drawdown halves the next buy");

    const auto hold = ob::make_strategy("buy_and_hold");
    const std::vector<ob::Candle> rise{flat(10000), flat(10000), flat(20000)};
    r = ob::run_backtest(rise, hold->signals(rise), hold->uses_drawdown_guard(), {10000.0, 0.001, 1});
    check(r.buys == 1 && r.sells == 1 && near(r.equity.back(), 19960.03987), "buy and hold pays both fees");

    check(ob::entry_fraction(11, 10, 9, -0.5) == 1.0 && ob::entry_fraction(11, 10, 9, 0.5) == 0.5 &&
              ob::entry_fraction(11, 10, 9, 1.0) == 0.0,
          "volatility sets the buy size");
    check(ob::entry_fraction(9, 10, 9, -0.5) == 0.0 && ob::entry_fraction(11, 10, 10, -0.5) == 0.0,
          "no buy without an uptrend");

    std::vector<ob::Candle> waves;
    for (int i = 0; i < 200; ++i) {
        waves.push_back(flat(10000 + 20 * i + (i * i) % 37));
    }
    const auto glsma_strategy = ob::make_strategy("glsma");
    const auto made = glsma_strategy->signals(waves);
    bool quiet = true;
    for (int i = 0; i < 119; ++i) {
        quiet = quiet && made[i].buy_fraction == 0.0;
    }
    check(quiet && made.size() == waves.size(), "no buy signal in the first 119 days");

    bool threw = false;
    try {
        ob::make_strategy("other");
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    check(threw, "unknown strategy name is rejected");

    std::cout << "failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
