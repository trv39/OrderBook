#include "strategy.hpp"

#include <cmath>
#include <stdexcept>

#include "bollinger.hpp"
#include "indicators.hpp"
#include "volatility.hpp"

namespace ob {

namespace {

class GlsmaStrategy : public Strategy {
public:
    std::vector<DaySignal> signals(const std::vector<Candle>& candles) const override {
        std::vector<double> closes;
        closes.reserve(candles.size());
        for (const Candle& candle : candles) {
            closes.push_back(static_cast<double>(candle.close));
        }
        const auto trend = glsma(closes, 30, 10.0);
        const auto z = volatility_zscore(closes, 20, 100);
        const auto bands = bollinger(closes, 20, 2.0);

        std::vector<DaySignal> out(candles.size());
        for (std::size_t i = 1; i < candles.size(); ++i) {
            out[i].buy_fraction = entry_fraction(closes[i], trend[i], trend[i - 1], z[i]);
            out[i].upper = bands.upper[i];
            out[i].lower = bands.lower[i];
        }
        return out;
    }

    bool uses_drawdown_guard() const override { return true; }
};

class BuyAndHoldStrategy : public Strategy {
public:
    std::vector<DaySignal> signals(const std::vector<Candle>& candles) const override {
        DaySignal always;
        always.buy_fraction = 1.0;
        return std::vector<DaySignal>(candles.size(), always);
    }

    bool uses_drawdown_guard() const override { return false; }
};

}

double entry_fraction(double close, double trend, double previous_trend, double z) {
    const bool uptrend = close > trend && trend > previous_trend;
    if (!uptrend || std::isnan(z) || z >= 1.0) {
        return 0.0;
    }
    return z <= 0.0 ? 1.0 : 0.5;
}

std::unique_ptr<Strategy> make_strategy(const std::string& name) {
    if (name == "glsma") {
        return std::make_unique<GlsmaStrategy>();
    }
    if (name == "buy_and_hold") {
        return std::make_unique<BuyAndHoldStrategy>();
    }
    throw std::invalid_argument("unknown strategy: " + name);
}

}
