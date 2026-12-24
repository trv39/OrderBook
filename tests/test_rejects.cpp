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

bool rejected(ob::OrderBook& book, ob::OrderId id, ob::Side side, ob::Quantity quantity) {
    try {
        book.add_limit({id, side, ob::OrderType::Limit, 100, quantity});
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

}

int main() {
    using ob::Side;

    {
        ob::OrderBook book;
        check(rejected(book, 1, Side::Buy, 0), "zero quantity is rejected");
        check(!rejected(book, 1, Side::Buy, 5), "rejected order does not use up its id");
    }
    {
        ob::OrderBook book;
        book.add_limit({1, Side::Sell, ob::OrderType::Limit, 100, 5});
        check(rejected(book, 1, Side::Sell, 5), "id of a waiting order is rejected");
        auto trades = book.add_limit({2, Side::Buy, ob::OrderType::Limit, 100, 10});
        check(trades.size() == 1 && trades[0].quantity == 5, "rejected order is not added");
        check(rejected(book, 1, Side::Sell, 5), "id of a filled order is rejected");
    }

    std::cout << "failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
