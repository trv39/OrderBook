#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <random>
#include <thread>
#include <vector>

#include "thread_safe_order_book.hpp"

using namespace ob;
using Clock = std::chrono::steady_clock;

namespace {

constexpr std::size_t kRequests = 1000000;
constexpr int kRuns = 5;
constexpr std::uint64_t kSeed = 42;

enum class Action { Limit, Market, Cancel };

struct Request {
    Action action{};
    Order order{};
};

struct Result {
    double per_second{};
    double p50{};
    double p99{};
    double p999{};
    double trades{};
    double cancels_ok{};
};

std::vector<Request> make_requests() {
    std::mt19937_64 rng(kSeed);
    std::vector<Request> requests;
    std::vector<OrderId> limit_ids;
    requests.reserve(kRequests);
    for (std::size_t i = 0; i < kRequests; ++i) {
        const OrderId id = i + 1;
        const auto roll = rng() % 100;
        const Side side = rng() % 2 == 0 ? Side::Buy : Side::Sell;
        const Price price = 9950 + static_cast<Price>(rng() % 101);
        const Quantity quantity = 1 + rng() % 10;
        if (roll >= 70 && roll < 90 && !limit_ids.empty()) {
            const OrderId target = limit_ids[rng() % limit_ids.size()];
            requests.push_back({Action::Cancel, {target, side, OrderType::Limit, 0, 0}});
        } else if (roll >= 90) {
            requests.push_back({Action::Market, {id, side, OrderType::Market, 0, quantity}});
        } else {
            requests.push_back({Action::Limit, {id, side, OrderType::Limit, price, quantity}});
            limit_ids.push_back(id);
        }
    }
    return requests;
}

double percentile(const std::vector<std::int64_t>& sorted, std::size_t per_thousand) {
    const std::size_t rank = (sorted.size() * per_thousand + 999) / 1000;
    return static_cast<double>(sorted[rank - 1]);
}

Result run_once(const std::vector<Request>& requests, int thread_count) {
    ThreadSafeOrderBook book;
    std::vector<std::int64_t> latencies(requests.size());
    std::atomic<std::size_t> trades{0};
    std::atomic<std::size_t> cancels_ok{0};
    std::atomic<int> ready{0};
    std::atomic<bool> go{false};
    std::vector<std::thread> threads;

    for (int t = 0; t < thread_count; ++t) {
        threads.emplace_back([&, t] {
            std::size_t my_trades = 0;
            std::size_t my_cancels = 0;
            ++ready;
            while (!go) {
                std::this_thread::yield();
            }
            for (std::size_t i = t; i < requests.size(); i += thread_count) {
                const Request& request = requests[i];
                const auto start = Clock::now();
                if (request.action == Action::Limit) {
                    my_trades += book.add_limit(request.order).size();
                } else if (request.action == Action::Market) {
                    my_trades += book.add_market(request.order).size();
                } else if (book.cancel(request.order.id)) {
                    ++my_cancels;
                }
                const auto stop = Clock::now();
                latencies[i] = std::chrono::duration_cast<std::chrono::nanoseconds>(stop - start).count();
            }
            trades += my_trades;
            cancels_ok += my_cancels;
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
            static_cast<double>(trades.load()),
            static_cast<double>(cancels_ok.load())};
}

double median(const std::vector<Result>& results, double Result::*field) {
    std::vector<double> values;
    for (const auto& result : results) {
        values.push_back(result.*field);
    }
    std::sort(values.begin(), values.end());
    return values[values.size() / 2];
}

}

int main() {
    const auto requests = make_requests();
    std::printf("requests %zu, runs per row %d, median shown\n", requests.size(), kRuns);
    std::printf("threads orders_per_sec p50_ns p99_ns p99.9_ns trades cancels_ok\n");
    for (int thread_count : {1, 2, 4, 8}) {
        std::vector<Result> results;
        for (int run = 0; run < kRuns; ++run) {
            results.push_back(run_once(requests, thread_count));
        }
        std::printf("%d %.0f %.0f %.0f %.0f %.0f %.0f\n",
                    thread_count,
                    median(results, &Result::per_second),
                    median(results, &Result::p50),
                    median(results, &Result::p99),
                    median(results, &Result::p999),
                    median(results, &Result::trades),
                    median(results, &Result::cancels_ok));
    }
}
