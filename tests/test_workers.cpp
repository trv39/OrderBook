#include "symbol_workers.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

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

    SymbolWorkers small(2, 2, 1);
    small.submit({CommandType::Limit, 0, {1, Side::Sell, OrderType::Limit, 100, 5}});
    small.submit({CommandType::Market, 1, {2, Side::Buy, OrderType::Market, 0, 5}});
    small.submit({CommandType::Market, 0, {3, Side::Buy, OrderType::Market, 0, 2}});
    small.submit({CommandType::Cancel, 0, {1, Side::Sell, OrderType::Limit, 0, 0}});
    small.submit({CommandType::Limit, 0, {1, Side::Sell, OrderType::Limit, 100, 5}});
    const WorkerTotals totals = small.finish();
    check(totals.filled == 2, "only the same symbol matches");
    check(totals.cancels_ok == 1, "cancel runs after its order");
    check(totals.rejected == 1, "reused id is counted as rejected");

    bool closed = false;
    try {
        small.submit({CommandType::Cancel, 0, {}});
    } catch (const std::logic_error&) {
        closed = true;
    }
    check(closed, "submit after finish is rejected");

    SymbolWorkers other(2, 1);
    bool unknown = false;
    try {
        other.submit({CommandType::Cancel, 2, {}});
    } catch (const std::out_of_range&) {
        unknown = true;
    }
    check(unknown, "unknown symbol is rejected");

    constexpr OrderId kPairs = 20000;
    SymbolWorkers many(8, 4);
    for (OrderId i = 0; i < kPairs; ++i) {
        const std::size_t symbol = i % 8;
        many.submit({CommandType::Limit, symbol, {i * 2 + 1, Side::Sell, OrderType::Limit, 100, 1}});
        many.submit({CommandType::Market, symbol, {i * 2 + 2, Side::Buy, OrderType::Market, 0, 1}});
    }
    check(many.finish().filled == kPairs, "all orders processed by four workers");

    std::cout << "failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
