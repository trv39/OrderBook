#include "sharded_order_book.hpp"

#include <atomic>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& name) {
    std::cout << (ok ? "PASS " : "FAIL ") << name << '\n';
    if (!ok) {
        ++failures;
    }
}

}

int main() {
    using namespace ob;

    ShardedOrderBook books(2);
    books.add_limit(0, {1, Side::Sell, OrderType::Limit, 100, 5});
    check(books.add_market(1, {2, Side::Buy, OrderType::Market, 0, 5}).empty(), "symbols do not match each other");
    check(!books.cancel(1, 1), "cancel on the wrong symbol fails");
    check(books.add_market(0, {3, Side::Buy, OrderType::Market, 0, 2}).size() == 1, "same symbol matches");
    check(books.cancel(0, 1), "cancel on the right symbol works");

    bool threw = false;
    try {
        books.cancel(2, 1);
    } catch (const std::out_of_range&) {
        threw = true;
    }
    check(threw, "unknown symbol is rejected");

    constexpr int kThreads = 4;
    constexpr int kPairs = 5000;
    ShardedOrderBook shared(2);
    std::atomic<Quantity> filled{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < kThreads; ++t) {
        threads.emplace_back([&, t] {
            const std::size_t symbol = t % 2;
            for (int i = 0; i < kPairs; ++i) {
                const OrderId id = static_cast<OrderId>(t * kPairs + i) * 2 + 1;
                shared.add_limit(symbol, {id, Side::Sell, OrderType::Limit, 100, 1});
                for (const Trade& trade : shared.add_market(symbol, {id + 1, Side::Buy, OrderType::Market, 0, 1})) {
                    filled += trade.quantity;
                }
            }
        });
    }
    for (auto& thread : threads) {
        thread.join();
    }
    check(filled == kThreads * kPairs, "all orders filled across threads");

    std::cout << "failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
