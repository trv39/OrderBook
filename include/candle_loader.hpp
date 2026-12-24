#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "types.hpp"

namespace ob {

struct Candle {
    std::int64_t day{};
    Price open{};
    Price high{};
    Price low{};
    Price close{};
    double volume{};
};

std::vector<Candle> load_candles(const std::string& folder, const std::string& symbol);

}
