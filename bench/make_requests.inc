struct Shadow {
    OrderBook book;
    std::vector<OrderId> ids;
    std::unordered_map<OrderId, Quantity> open;

    void apply(const std::vector<Trade>& trades, OrderId incoming) {
        for (const Trade& trade : trades) {
            const OrderId resting = trade.buy_order_id == incoming ? trade.sell_order_id : trade.buy_order_id;
            const auto found = open.find(resting);
            found->second -= trade.quantity;
            if (found->second == 0) {
                open.erase(found);
            }
        }
    }

    bool take_resting(std::mt19937_64& rng, OrderId& target) {
        while (!ids.empty()) {
            const std::size_t at = rng() % ids.size();
            const OrderId id = ids[at];
            ids[at] = ids.back();
            ids.pop_back();
            if (open.erase(id) == 1) {
                target = id;
                return true;
            }
        }
        return false;
    }
};

std::vector<Command> make_requests(std::size_t symbols) {
    std::mt19937_64 rng(kSeed);
    std::vector<Shadow> shadows(symbols);
    std::vector<Command> requests;
    requests.reserve(kRequests);
    for (std::size_t i = 0; i < kRequests; ++i) {
        const OrderId id = i + 1;
        const auto roll = rng() % 100;
        const std::size_t symbol = rng() % symbols;
        const Side side = rng() % 2 == 0 ? Side::Buy : Side::Sell;
        const Price price = 9950 + static_cast<Price>(rng() % 101);
        const Quantity quantity = 1 + rng() % 10;
        Shadow& shadow = shadows[symbol];
        OrderId target = 0;
        if (roll >= 70 && roll < 90 && shadow.take_resting(rng, target)) {
            shadow.book.cancel(target);
            requests.push_back({CommandType::Cancel, symbol, {target, side, OrderType::Limit, 0, 0}});
        } else if (roll >= 90) {
            const Order order{id, side, OrderType::Market, 0, quantity};
            shadow.apply(shadow.book.add_market(order), id);
            requests.push_back({CommandType::Market, symbol, order});
        } else {
            const Order order{id, side, OrderType::Limit, price, quantity};
            const auto trades = shadow.book.add_limit(order);
            Quantity left = quantity;
            for (const Trade& trade : trades) {
                left -= trade.quantity;
            }
            shadow.apply(trades, id);
            if (left > 0) {
                shadow.open[id] = left;
                shadow.ids.push_back(id);
            }
            requests.push_back({CommandType::Limit, symbol, order});
        }
    }
    return requests;
}

