#include <exception>
#include <iomanip>
#include <iostream>
#include <string>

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
        std::cout << std::fixed << std::setprecision(2);
        for (const std::string symbol : {"BTCUSDT", "ETHUSDT"}) {
            const auto candles = ob::load_candles("data/raw", symbol);
            for (const double slippage : {0.0, 0.0005, 0.001}) {
                ob::BacktestConfig config;
                config.slippage_rate = slippage;

                const auto glsma = ob::make_strategy("glsma");
                const auto strategy = ob::run_backtest(candles, glsma->signals(candles),
                                                       glsma->uses_drawdown_guard(), config);
                double exposure = 0.0;
                for (const double value : strategy.exposure) {
                    exposure += value;
                }
                exposure /= static_cast<double>(strategy.exposure.size());

                const auto hold = ob::make_strategy("buy_and_hold");
                auto signals = hold->signals(candles);
                const auto full = ob::run_backtest(candles, signals, false, config);
                for (auto& signal : signals) {
                    signal.buy_fraction = exposure;
                }
                const auto matched = ob::run_backtest(candles, signals, false, config);

                std::cout << symbol << " slippage%=" << slippage * 100.0 << '\n';
                print_row("glsma", strategy);
                print_row("hold_full", full);
                print_row("hold_matched", matched);
            }
        }
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
