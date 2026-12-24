#include <atomic>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>

#include "thread_safe_order_book.hpp"

using namespace ob;

namespace {

constexpr int kThreads = 4;
constexpr int kOrders = 1000;
constexpr int kTotal = kThreads * kOrders;

int failures = 0;

void check(bool passed, const char* name) {
    std::cout << (passed ? "PASS " : "FAIL ") << name << '\n';
    if (!passed) {
        ++failures;
    }
}

template <typename Work>
void run_together(int count, Work work) {
    std::atomic<bool> go{false};
    std::vector<std::thread> threads;
    for (int t = 0; t < count; ++t) {
        threads.emplace_back([&, t] {
            while (!go) {
                std::this_thread::yield();
            }
            work(t);
        });
    }
    go = true;
    for (auto& thread : threads) {
        thread.join();
    }
}

Quantity total(const std::vector<Trade>& trades) {
    Quantity sum = 0;
    for (const auto& trade : trades) {
        sum += trade.quantity;
    }
    return sum;
}

void buyers_and_sellers() {
    ThreadSafeOrderBook book;
    std::atomic<Quantity> traded{0};
    run_together(2 * kThreads, [&](int t) {
        const Side side = t < kThreads ? Side::Buy : Side::Sell;
        for (int i = 0; i < kOrders; ++i) {
            const OrderId id = t * kOrders + i + 1;
            traded += total(book.add_limit({id, side, OrderType::Limit, 100, 1}));
        }
    });
    check(traded == kTotal, "every buy matched a sell");
    const OrderId next = 2 * kTotal + 1;
    check(book.add_market({next, Side::Buy, OrderType::Market, 0, 1}).empty(), "no sells left over");
    check(book.add_market({next + 1, Side::Sell, OrderType::Market, 0, 1}).empty(), "no buys left over");
}

void cancel_against_market() {
    ThreadSafeOrderBook book;
    for (int i = 0; i < kTotal; ++i) {
        book.add_limit({static_cast<OrderId>(i + 1), Side::Sell, OrderType::Limit, 100, 1});
    }
    std::atomic<Quantity> traded{0};
    std::atomic<Quantity> cancelled{0};
    run_together(2 * kThreads, [&](int t) {
        for (int i = 0; i < kOrders; ++i) {
            if (t < kThreads) {
                if (book.cancel(t * kOrders + i + 1)) {
                    ++cancelled;
                }
            } else {
                const OrderId id = kTotal + (t - kThreads) * kOrders + i + 1;
                traded += total(book.add_market({id, Side::Buy, OrderType::Market, 0, 1}));
            }
        }
    });
    check(traded + cancelled == kTotal, "each sell was traded or cancelled, never both");
}

void same_id_from_many_threads() {
    ThreadSafeOrderBook book;
    std::atomic<int> accepted{0};
    std::atomic<int> rejected{0};
    run_together(kThreads, [&](int) {
        for (int i = 0; i < kOrders; ++i) {
            try {
                book.add_limit({static_cast<OrderId>(i + 1), Side::Buy, OrderType::Limit, 100, 1});
                ++accepted;
            } catch (const std::invalid_argument&) {
                ++rejected;
            }
        }
    });
    check(accepted == kOrders, "each id accepted once");
    check(rejected == kTotal - kOrders, "repeat ids rejected");
}

}

int main() {
    buyers_and_sellers();
    cancel_against_market();
    same_id_from_many_threads();
    std::cout << "failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
