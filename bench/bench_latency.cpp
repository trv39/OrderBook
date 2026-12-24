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

constexpr std::size_t kRequests = 200000;
constexpr std::size_t kSymbols = 8;
constexpr int kRuns = 5;
constexpr std::uint64_t kSeed = 42;

#include "make_requests.inc"

struct Result {
    double sent_per_second{};
    double p50{};
    double p99{};
    double p999{};
};

double percentile(const std::vector<double>& sorted, std::size_t per_thousand) {
    const std::size_t rank = (sorted.size() * per_thousand + 999) / 1000;
    return sorted[rank - 1];
}

Result run_once(const std::vector<Command>& requests, std::size_t workers, std::size_t batch, double rate) {
    SymbolWorkers engine(kSymbols, workers, batch);
    engine.record_times();
    std::vector<Clock::time_point> due(requests.size());
    const std::chrono::duration<double, std::nano> gap(1e9 / rate);

    const auto begin = Clock::now();
    for (std::size_t i = 0; i < requests.size(); ++i) {
        due[i] = begin + std::chrono::duration_cast<Clock::duration>(gap * static_cast<double>(i));
        while (Clock::now() < due[i]) {
        }
        engine.submit(requests[i]);
    }
    const std::chrono::duration<double> sending = Clock::now() - begin;
    engine.finish();

    std::vector<double> delays;
    delays.reserve(requests.size());
    std::vector<std::size_t> next(workers, 0);
    for (std::size_t i = 0; i < requests.size(); ++i) {
        const std::size_t w = requests[i].symbol % workers;
        const auto done = engine.completion_times(w).at(next[w]++);
        delays.push_back(std::chrono::duration<double, std::nano>(done - due[i]).count());
    }
    std::sort(delays.begin(), delays.end());
    return {requests.size() / sending.count(),
            percentile(delays, 500),
            percentile(delays, 990),
            percentile(delays, 999)};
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
    const auto requests = make_requests(kSymbols);
    std::printf("requests %zu, symbols %zu, runs per row %d, median shown\n", kRequests, kSymbols, kRuns);
    std::printf("target_rate workers batch sent_rate p50_ns p99_ns p99.9_ns\n");
    for (double rate : {100000.0, 1000000.0, 5000000.0}) {
        for (std::size_t workers : {1, 4, 8}) {
            for (std::size_t batch : {1, 256}) {
                std::vector<Result> results;
                for (int run = 0; run < kRuns; ++run) {
                    results.push_back(run_once(requests, workers, batch, rate));
                }
                std::printf("%.0f %zu %zu %.0f %.0f %.0f %.0f\n",
                            rate,
                            workers,
                            batch,
                            median(results, &Result::sent_per_second),
                            median(results, &Result::p50),
                            median(results, &Result::p99),
                            median(results, &Result::p999));
                std::fflush(stdout);
            }
        }
    }
}
