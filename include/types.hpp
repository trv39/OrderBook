#pragma once

#include <cstdint>

namespace ob {

using OrderId = std::uint64_t;
using Price = std::int64_t;
using Quantity = std::uint64_t;

enum class Side { Buy, Sell };

enum class OrderType { Market, Limit };

struct Order {
    OrderId id{};
    Side side{};
    OrderType type{};
    Price price{};
    Quantity quantity{};
};

struct Trade {
    OrderId buy_order_id{};
    OrderId sell_order_id{};
    Price price{};
    Quantity quantity{};
};

}
