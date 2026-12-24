#include <iostream>
#include <stdexcept>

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

ob::Order market(ob::OrderId id, ob::Side side, ob::Quantity quantity) {
    return {id, side, ob::OrderType::Market, 0, quantity};
}

}

int main() {
    using ob::Side;

    {
        ob::OrderBook book;
        book.add_limit(limit(1, Side::Sell, 102, 5));
        book.add_limit(limit(2, Side::Sell, 101, 5));
        auto trades = book.add_market(market(3, Side::Buy, 8));
        check(trades.size() == 2 && trades[0].price == 101 && trades[0].quantity == 5
                  && trades[1].price == 102 && trades[1].quantity == 3,
              "market buy takes best prices first");
    }
    {
        ob::OrderBook book;
        book.add_limit(limit(1, Side::Buy, 100, 4));
        auto trades = book.add_market(market(2, Side::Sell, 10));
        check(trades.size() == 1 && trades[0].quantity == 4, "market sell fills what is available");
        check(book.add_limit(limit(3, Side::Buy, 100, 6)).empty(), "unfilled rest is cancelled");
        check(!book.cancel(2), "market order never waits in the book");
    }
    {
        ob::OrderBook book;
        check(book.add_market(market(1, Side::Buy, 5)).empty(), "empty book gives no trade");
        bool reused = false;
        try {
            book.add_market(market(1, Side::Buy, 5));
        } catch (const std::invalid_argument&) {
            reused = true;
        }
        check(reused, "reused id is rejected");
        bool zero = false;
        try {
            book.add_market(market(2, Side::Buy, 0));
        } catch (const std::invalid_argument&) {
            zero = true;
        }
        check(zero, "zero quantity is rejected");
    }

    std::cout << "failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
