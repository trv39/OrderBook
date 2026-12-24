#pragma once

#include <mutex>
#include <vector>

#include "order_book.hpp"

namespace ob {

class ThreadSafeOrderBook {
public:
    std::vector<Trade> add_limit(Order order) {
        std::lock_guard<std::mutex> lock(mutex_);
        return book_.add_limit(order);
    }

    std::vector<Trade> add_market(Order order) {
        std::lock_guard<std::mutex> lock(mutex_);
        return book_.add_market(order);
    }

    bool cancel(OrderId id) {
        std::lock_guard<std::mutex> lock(mutex_);
        return book_.cancel(id);
    }

private:
    std::mutex mutex_;
    OrderBook book_;
};

}
