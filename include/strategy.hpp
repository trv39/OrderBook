#pragma once

#include <limits>
#include <memory>
#include <string>
#include <vector>

#include "candle_loader.hpp"

namespace ob {

struct DaySignal {
    double buy_fraction{0.0};
    double upper{std::numeric_limits<double>::infinity()};
    double lower{0.0};
};

class Strategy {
public:
    virtual ~Strategy() = default;
    virtual std::vector<DaySignal> signals(const std::vector<Candle>& candles) const = 0;
    virtual bool uses_drawdown_guard() const = 0;
};

double entry_fraction(double close, double trend, double previous_trend, double z);

std::unique_ptr<Strategy> make_strategy(const std::string& name);

}
