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

}

int main() {
    using ob::Side;

    {
        ob::OrderBook book;
        book.add_limit(limit(1, Side::Sell, 100, 5));
        check(book.cancel(1), "waiting order can be cancelled");
        check(book.add_limit(limit(2, Side::Buy, 100, 5)).empty(), "cancelled order does not trade");
        check(!book.cancel(1), "second cancel returns false");
        check(!book.cancel(99), "unknown id returns false");
    }
    {
        ob::OrderBook book;
        book.add_limit(limit(1, Side::Buy, 100, 5));
        book.add_limit(limit(2, Side::Buy, 100, 5));
        book.add_limit(limit(3, Side::Buy, 100, 5));
        book.cancel(2);
        auto trades = book.add_limit(limit(4, Side::Sell, 100, 10));
        check(trades.size() == 2 && trades[0].buy_order_id == 1 && trades[1].buy_order_id == 3,
              "queue order is kept after a middle cancel");
        check(!book.cancel(1), "filled order returns false");
    }
    {
        ob::OrderBook book;
        book.add_limit(limit(1, Side::Sell, 100, 10));
        book.add_limit(limit(2, Side::Buy, 100, 4));
        check(book.cancel(1), "partly filled order can be cancelled");
        check(book.add_limit(limit(3, Side::Buy, 100, 6)).empty(), "unfilled part is removed");
    }

    std::cout << "failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
