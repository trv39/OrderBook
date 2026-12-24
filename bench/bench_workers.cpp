#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <random>
#include <unordered_map>
#include <vector>

#include "symbol_workers.hpp"

using namespace ob;
using Clock = std::chrono::steady_clock;

namespace {

constexpr std::size_t kRequests = 1000000;
constexpr int kRuns = 5;
constexpr std::uint64_t kSeed = 42;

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

struct Result {
    double per_second{};
    double cancels_ok{};
    double filled{};
};

Result run_direct(const std::vector<Command>& requests, std::size_t symbols) {
    std::vector<OrderBook> books(symbols);
    WorkerTotals totals;
    const auto begin = Clock::now();
    for (const Command& request : requests) {
        OrderBook& book = books[request.symbol];
        if (request.type == CommandType::Cancel) {
            totals.cancels_ok += book.cancel(request.order.id) ? 1 : 0;
            continue;
        }
        const auto trades = request.type == CommandType::Limit ? book.add_limit(request.order)
                                                               : book.add_market(request.order);
        for (const Trade& trade : trades) {
            totals.filled += trade.quantity;
        }
    }
    const std::chrono::duration<double> seconds = Clock::now() - begin;
    return {requests.size() / seconds.count(), static_cast<double>(totals.cancels_ok),
            static_cast<double>(totals.filled)};
}

Result run_workers(const std::vector<Command>& requests, std::size_t symbols, std::size_t workers) {
    SymbolWorkers engine(symbols, workers);
    const auto begin = Clock::now();
    for (const Command& request : requests) {
        engine.submit(request);
    }
    const WorkerTotals totals = engine.finish();
    const std::chrono::duration<double> seconds = Clock::now() - begin;
    return {requests.size() / seconds.count(), static_cast<double>(totals.cancels_ok),
            static_cast<double>(totals.filled)};
}

double median(const std::vector<Result>& results, double Result::*field) {
    std::vector<double> values;
    for (const auto& result : results) {
        values.push_back(result.*field);
    }
    std::sort(values.begin(), values.end());
    return values[values.size() / 2];
}

template <typename Run>
void report(std::size_t symbols, const char* mode, std::size_t workers, Run run) {
    std::vector<Result> results;
    for (int i = 0; i < kRuns; ++i) {
        results.push_back(run());
    }
    std::printf("%zu %s %zu %.0f %.0f %.0f\n",
                symbols,
                mode,
                workers,
                median(results, &Result::per_second),
                median(results, &Result::cancels_ok),
                median(results, &Result::filled));
}

}

int main() {
    std::printf("requests %zu, runs per row %d, median shown\n", kRequests, kRuns);
    std::printf("symbols mode workers orders_per_sec cancels_ok filled\n");
    for (std::size_t symbols : {2, 8}) {
        const auto requests = make_requests(symbols);
        report(symbols, "direct", 0, [&] { return run_direct(requests, symbols); });
        for (std::size_t workers : {1, 2, 4, 8}) {
            if (workers <= symbols) {
                report(symbols, "queue", workers, [&] { return run_workers(requests, symbols, workers); });
            }
        }
    }
}
