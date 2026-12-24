#include <exception>
#include <iomanip>
#include <iostream>
#include <string>

#include "backtest.hpp"
#include "metrics.hpp"

int main() {
    try {
        const ob::BacktestConfig config;
        std::cout << std::fixed << std::setprecision(2);
        for (const std::string symbol : {"BTCUSDT", "ETHUSDT"}) {
            const auto candles = ob::load_candles("data/raw", symbol);
            std::cout << symbol << " days loaded: " << candles.size() << '\n';
            for (const std::string name : {"glsma", "buy_and_hold"}) {
                const auto strategy = ob::make_strategy(name);
                const auto result = ob::run_backtest(candles, strategy->signals(candles),
                                                     strategy->uses_drawdown_guard(), config);
                std::cout << "  " << name
                          << " final=" << result.equity.back()
                          << " return%=" << ob::total_return_percent(result.equity)
                          << " maxDD%=" << ob::max_drawdown_percent(result.equity)
                          << " sharpe=" << ob::sharpe_ratio(result.equity, 365.0)
                          << " buys=" << result.buys
                          << " sells=" << result.sells
                          << " fees=" << result.fees
                          << " days=" << result.equity.size() - 1 << '\n';
            }
        }
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
