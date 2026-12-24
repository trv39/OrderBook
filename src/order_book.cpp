#include "order_book.hpp"

#include <algorithm>
#include <stdexcept>

namespace ob {

namespace {

template <typename Levels, typename Crosses, typename Index>
void match(Order& incoming, Levels& levels, Crosses crosses, std::vector<Trade>& trades, Index& index) {
    while (incoming.quantity > 0 && !levels.empty() && crosses(levels.begin()->first)) {
        auto level = levels.begin();
        Order& resting = level->second.front();
        const Quantity filled = std::min(incoming.quantity, resting.quantity);
        const bool buying = incoming.side == Side::Buy;

        trades.push_back({buying ? incoming.id : resting.id,
                          buying ? resting.id : incoming.id,
                          level->first,
                          filled});

        incoming.quantity -= filled;
        resting.quantity -= filled;

        if (resting.quantity == 0) {
            index.erase(resting.id);
            level->second.pop_front();
        }
        if (level->second.empty()) {
            levels.erase(level);
        }
    }
}

template <typename Levels>
void remove(Levels& levels, std::list<Order>::iterator position) {
    auto level = levels.find(position->price);
    level->second.erase(position);
    if (level->second.empty()) {
        levels.erase(level);
    }
}

}

std::vector<Trade> OrderBook::add_limit(Order order) {
    if (order.quantity == 0) {
        throw std::invalid_argument("quantity must be above 0");
    }
    if (!seen_ids_.insert(order.id).second) {
        throw std::invalid_argument("order id already used");
    }

    std::vector<Trade> trades;

    if (order.side == Side::Buy) {
        match(order, asks_, [&](Price ask) { return ask <= order.price; }, trades, resting_);
        if (order.quantity > 0) {
            auto& queue = bids_[order.price];
            resting_[order.id] = queue.insert(queue.end(), order);
        }
    } else {
        match(order, bids_, [&](Price bid) { return bid >= order.price; }, trades, resting_);
        if (order.quantity > 0) {
            auto& queue = asks_[order.price];
            resting_[order.id] = queue.insert(queue.end(), order);
        }
    }

    return trades;
}

bool OrderBook::cancel(OrderId id) {
    auto found = resting_.find(id);
    if (found == resting_.end()) {
        return false;
    }

    const auto position = found->second;
    if (position->side == Side::Buy) {
        remove(bids_, position);
    } else {
        remove(asks_, position);
    }
    resting_.erase(found);
    return true;
}

}

namespace ob {

std::vector<Trade> OrderBook::add_market(Order order) {
    if (order.quantity == 0) {
        throw std::invalid_argument("quantity must be above 0");
    }
    if (!seen_ids_.insert(order.id).second) {
        throw std::invalid_argument("order id already used");
    }

    std::vector<Trade> trades;
    const auto any_price = [](Price) { return true; };

    if (order.side == Side::Buy) {
        match(order, asks_, any_price, trades, resting_);
    } else {
        match(order, bids_, any_price, trades, resting_);
    }

    return trades;
}

}
