#include <exception>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "backtest.hpp"
#include "metrics.hpp"

namespace {

void print_row(const std::string& name, const ob::BacktestResult& result) {
    std::cout << "  " << name
              << " return%=" << ob::total_return_percent(result.equity)
              << " maxDD%=" << ob::max_drawdown_percent(result.equity)
              << " sharpe=" << ob::sharpe_ratio(result.equity, 365.0) << '\n';
}

}

int main() {
    try {
        const ob::BacktestConfig config;
        std::cout << std::fixed << std::setprecision(2);
        for (const std::string symbol : {"BTCUSDT", "ETHUSDT"}) {
            const auto candles = ob::load_candles("data/raw", symbol);
            const auto glsma = ob::make_strategy("glsma");
            const auto strategy = ob::run_backtest(candles, glsma->signals(candles),
                                                   glsma->uses_drawdown_guard(), config);

            double held_days = 0.0;
            double exposure = 0.0;
            for (std::size_t i = 0; i < strategy.held.size(); ++i) {
                held_days += strategy.held[i] ? 1.0 : 0.0;
                exposure += strategy.exposure[i];
            }
            held_days /= static_cast<double>(strategy.held.size());
            exposure /= static_cast<double>(strategy.exposure.size());

            const auto hold = ob::make_strategy("buy_and_hold");
            auto signals = hold->signals(candles);
            const auto full = ob::run_backtest(candles, signals, false, config);
            for (auto& signal : signals) {
                signal.buy_fraction = exposure;
            }
            const auto matched = ob::run_backtest(candles, signals, false, config);

            std::cout << symbol << " time_invested%=" << held_days * 100.0
                      << " average_invested%=" << exposure * 100.0 << '\n';
            print_row("glsma", strategy);
            print_row("hold_full", full);
            print_row("hold_matched", matched);
        }
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
