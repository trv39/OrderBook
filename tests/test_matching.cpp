#include <iostream>

#include "order_book.hpp"

namespace {

int failures = 0;

void check(bool condition, const char* name) {
    std::cout << (condition ? "PASS " : "FAIL ") << name << '\n';
    if (!condition) {
        ++failures;
    }
}

ob::Order limit(ob::OrderId id, ob::Side side, ob::Price price, ob::Quantity quantity) {
    return {id, side, ob::OrderType::Limit, price, quantity};
}

bool same(const ob::Trade& t, ob::OrderId buy, ob::OrderId sell, ob::Price price, ob::Quantity quantity) {
    return t.buy_order_id == buy && t.sell_order_id == sell && t.price == price && t.quantity == quantity;
}

}

int main() {
    using ob::Side;

    {
        ob::OrderBook book;
        book.add_limit(limit(1, Side::Sell, 101, 5));
        auto trades = book.add_limit(limit(2, Side::Buy, 100, 5));
        check(trades.empty(), "no trade when prices do not cross");
    }
    {
        ob::OrderBook book;
        book.add_limit(limit(1, Side::Sell, 102, 5));
        book.add_limit(limit(2, Side::Sell, 101, 5));
        auto trades = book.add_limit(limit(3, Side::Buy, 102, 8));
        check(trades.size() == 2 && same(trades[0], 3, 2, 101, 5) && same(trades[1], 3, 1, 102, 3),
              "best price fills first");
    }
    {
        ob::OrderBook book;
        book.add_limit(limit(1, Side::Buy, 100, 5));
        book.add_limit(limit(2, Side::Buy, 100, 5));
        auto trades = book.add_limit(limit(3, Side::Sell, 100, 7));
        check(trades.size() == 2 && same(trades[0], 1, 3, 100, 5) && same(trades[1], 2, 3, 100, 2),
              "same price fills oldest first");
    }
    {
        ob::OrderBook book;
        book.add_limit(limit(1, Side::Sell, 101, 4));
        book.add_limit(limit(2, Side::Buy, 101, 10));
        auto trades = book.add_limit(limit(3, Side::Sell, 101, 6));
        check(trades.size() == 1 && same(trades[0], 2, 3, 101, 6), "unfilled rest stays in the book");
    }

    std::cout << "failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
