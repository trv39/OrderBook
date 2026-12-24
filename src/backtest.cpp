#include "backtest.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "account.hpp"

namespace ob {

BacktestResult run_backtest(const std::vector<Candle>& candles, const std::vector<DaySignal>& signals,
                            bool drawdown_guard, const BacktestConfig& config) {
    if (signals.size() != candles.size() || config.first_day == 0 || config.first_day >= candles.size()) {
        throw std::invalid_argument("run_backtest: bad input sizes");
    }

    if (!(config.slippage_rate >= 0.0 && config.slippage_rate < 1.0)) {
        throw std::invalid_argument("run_backtest: bad slippage rate");
    }

    Account account(config.cash, config.fee_rate);
    BacktestResult result;
    result.equity.push_back(config.cash);

    double peak = config.cash;
    bool halve = false;
    bool sell_at_open = false;
    int paused = 0;

    const auto sell = [&](Price price) {
        const Fill fill = account.sell_all(std::llround(static_cast<double>(price) * (1.0 - config.slippage_rate)));
        if (fill.quantity > 0) {
            ++result.sells;
            result.fees += fill.fee;
        }
    };

    for (std::size_t i = config.first_day; i < candles.size(); ++i) {
        const Candle& day = candles[i];
        const DaySignal& signal = signals[i - 1];
        const double open = static_cast<double>(day.open);
        bool held_today = account.units() > 0;

        if (sell_at_open) {
            sell(day.open);
            sell_at_open = false;
        } else if (account.units() == 0 && paused == 0 && signal.buy_fraction > 0.0 &&
                   open < signal.upper && open > signal.lower) {
            const double fraction = halve ? signal.buy_fraction * 0.5 : signal.buy_fraction;
            const Fill fill = account.buy(std::llround(open * (1.0 + config.slippage_rate)), fraction);
            if (fill.quantity > 0) {
                ++result.buys;
                held_today = true;
                result.fees += fill.fee;
            }
        }

        if (account.units() > 0) {
            if (open >= signal.upper || open <= signal.lower) {
                sell(day.open);
            } else if (static_cast<double>(day.low) <= signal.lower) {
                sell(std::llround(signal.lower));
            } else if (static_cast<double>(day.high) >= signal.upper) {
                sell(std::llround(signal.upper));
            }
        }

        if (i + 1 == candles.size()) {
            sell(day.close);
        }

        const double equity = account.equity(day.close);
        result.equity.push_back(equity);
        result.held.push_back(held_today);
        result.exposure.push_back((equity - account.cash()) / equity);

        if (!drawdown_guard) {
            continue;
        }
        if (paused > 0) {
            if (--paused == 0) {
                peak = equity;
                halve = false;
            }
            continue;
        }
        peak = std::max(peak, equity);
        const double drawdown = 1.0 - equity / peak;
        halve = drawdown >= 0.10;
        if (drawdown >= 0.20) {
            sell_at_open = account.units() > 0;
            paused = 30;
        }
    }

    return result;
}

}
