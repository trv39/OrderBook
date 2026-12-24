#pragma once

#include <cstddef>
#include <vector>

#include "strategy.hpp"

namespace ob {

struct BacktestConfig {
    double cash{10000.0};
    double fee_rate{0.001};
    std::size_t first_day{120};
    double slippage_rate{0.0};
};

struct BacktestResult {
    std::vector<double> equity;
    int buys{0};
    int sells{0};
    double fees{0.0};
    std::vector<bool> held;
    std::vector<double> exposure;
};

BacktestResult run_backtest(const std::vector<Candle>& candles, const std::vector<DaySignal>& signals,
                            bool drawdown_guard, const BacktestConfig& config);

}
