#pragma once

#include <cstddef>
#include <stdexcept>
#include <vector>

#include "thread_safe_order_book.hpp"

namespace ob {

class ShardedOrderBook {
public:
    explicit ShardedOrderBook(std::size_t symbols) : books_(symbols) {
        if (symbols == 0) {
            throw std::invalid_argument("need at least one symbol");
        }
    }

    std::vector<Trade> add_limit(std::size_t symbol, Order order) {
        return books_.at(symbol).add_limit(order);
    }

    std::vector<Trade> add_market(std::size_t symbol, Order order) {
        return books_.at(symbol).add_market(order);
    }

    bool cancel(std::size_t symbol, OrderId id) {
        return books_.at(symbol).cancel(id);
    }

private:
    std::vector<ThreadSafeOrderBook> books_;
};

}
