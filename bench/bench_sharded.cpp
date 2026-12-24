#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <random>
#include <thread>
#include <unordered_map>
#include <vector>

#include "sharded_order_book.hpp"

using namespace ob;
using Clock = std::chrono::steady_clock;

namespace {

constexpr std::size_t kRequests = 1000000;
constexpr int kRuns = 5;
constexpr std::uint64_t kSeed = 42;

enum class Action { Limit, Market, Cancel };

struct Request {
    Action action{};
    std::size_t symbol{};
    Order order{};
};

struct Result {
    double per_second{};
    double p50{};
    double p99{};
    double p999{};
    double cancels_ok{};
    double cancels_sent{};
};

class SingleLockBooks {
public:
    explicit SingleLockBooks(std::size_t symbols) : books_(symbols) {}

    std::vector<Trade> add_limit(std::size_t symbol, Order order) {
        std::lock_guard<std::mutex> lock(mutex_);
        return books_[symbol].add_limit(order);
    }

    std::vector<Trade> add_market(std::size_t symbol, Order order) {
        std::lock_guard<std::mutex> lock(mutex_);
        return books_[symbol].add_market(order);
    }

    bool cancel(std::size_t symbol, OrderId id) {
        std::lock_guard<std::mutex> lock(mutex_);
        return books_[symbol].cancel(id);
    }

private:
    std::mutex mutex_;
    std::vector<OrderBook> books_;
};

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

std::vector<Request> make_requests(std::size_t symbols) {
    std::mt19937_64 rng(kSeed);
    std::vector<Shadow> shadows(symbols);
    std::vector<Request> requests;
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
            requests.push_back({Action::Cancel, symbol, {target, side, OrderType::Limit, 0, 0}});
        } else if (roll >= 90) {
            const Order order{id, side, OrderType::Market, 0, quantity};
            shadow.apply(shadow.book.add_market(order), id);
            requests.push_back({Action::Market, symbol, order});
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
            requests.push_back({Action::Limit, symbol, order});
        }
    }
    return requests;
}

double percentile(const std::vector<std::int64_t>& sorted, std::size_t per_thousand) {
    const std::size_t rank = (sorted.size() * per_thousand + 999) / 1000;
    return static_cast<double>(sorted[rank - 1]);
}

template <typename Books>
Result run_once(const std::vector<Request>& requests, std::size_t symbols, int thread_count) {
    Books books(symbols);
    std::vector<std::int64_t> latencies(requests.size());
    std::atomic<std::size_t> cancels_ok{0};
    std::atomic<std::size_t> cancels_sent{0};
    std::atomic<std::size_t> trades{0};
    std::atomic<int> ready{0};
    std::atomic<bool> go{false};
    std::vector<std::thread> threads;

    for (int t = 0; t < thread_count; ++t) {
        threads.emplace_back([&, t] {
            std::size_t my_ok = 0;
            std::size_t my_sent = 0;
            std::size_t my_trades = 0;
            ++ready;
            while (!go) {
                std::this_thread::yield();
            }
            for (std::size_t i = t; i < requests.size(); i += thread_count) {
                const Request& request = requests[i];
                const auto start = Clock::now();
                if (request.action == Action::Limit) {
                    my_trades += books.add_limit(request.symbol, request.order).size();
                } else if (request.action == Action::Market) {
                    my_trades += books.add_market(request.symbol, request.order).size();
                } else {
                    ++my_sent;
                    if (books.cancel(request.symbol, request.order.id)) {
                        ++my_ok;
                    }
                }
                const auto stop = Clock::now();
                latencies[i] = std::chrono::duration_cast<std::chrono::nanoseconds>(stop - start).count();
            }
            cancels_ok += my_ok;
            cancels_sent += my_sent;
            trades += my_trades;
        });
    }

    while (ready != thread_count) {
        std::this_thread::yield();
    }
    const auto begin = Clock::now();
    go = true;
    for (auto& thread : threads) {
        thread.join();
    }
    const std::chrono::duration<double> seconds = Clock::now() - begin;

    std::sort(latencies.begin(), latencies.end());
    return {requests.size() / seconds.count(),
            percentile(latencies, 500),
            percentile(latencies, 990),
            percentile(latencies, 999),
            static_cast<double>(cancels_ok.load()),
            static_cast<double>(cancels_sent.load())};
}

double median(const std::vector<Result>& results, double Result::*field) {
    std::vector<double> values;
    for (const auto& result : results) {
        values.push_back(result.*field);
    }
    std::sort(values.begin(), values.end());
    return values[values.size() / 2];
}

template <typename Books>
void report(const char* name, const std::vector<Request>& requests, std::size_t symbols) {
    for (int thread_count : {1, 2, 4, 8}) {
        std::vector<Result> results;
        for (int run = 0; run < kRuns; ++run) {
            results.push_back(run_once<Books>(requests, symbols, thread_count));
        }
        std::printf("%zu %s %d %.0f %.0f %.0f %.0f %.0f %.0f\n",
                    symbols,
                    name,
                    thread_count,
                    median(results, &Result::per_second),
                    median(results, &Result::p50),
                    median(results, &Result::p99),
                    median(results, &Result::p999),
                    median(results, &Result::cancels_ok),
                    median(results, &Result::cancels_sent));
    }
}

}

int main() {
    std::printf("requests %zu, runs per row %d, median shown\n", kRequests, kRuns);
    std::printf("symbols lock threads orders_per_sec p50_ns p99_ns p99.9_ns cancels_ok cancels_sent\n");
    for (std::size_t symbols : {2, 8}) {
        const auto requests = make_requests(symbols);
        report<SingleLockBooks>("single", requests, symbols);
        report<ShardedOrderBook>("per_symbol", requests, symbols);
    }
}
