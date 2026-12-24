#pragma once

#include <functional>
#include <list>
#include <map>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "types.hpp"

namespace ob {

class OrderBook {
public:
    OrderBook() = default;
    OrderBook(const OrderBook&) = delete;
    OrderBook& operator=(const OrderBook&) = delete;

    std::vector<Trade> add_limit(Order order);
    std::vector<Trade> add_market(Order order);
    bool cancel(OrderId id);

private:
    std::map<Price, std::list<Order>, std::greater<Price>> bids_;
    std::map<Price, std::list<Order>> asks_;
    std::unordered_set<OrderId> seen_ids_;
    std::unordered_map<OrderId, std::list<Order>::iterator> resting_;
};

}
