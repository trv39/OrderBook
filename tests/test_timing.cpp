#include "symbol_workers.hpp"

#include <algorithm>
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
    const Command cancel{CommandType::Cancel, 0, {}};
    Command second = cancel;
    second.symbol = 1;

    SymbolWorkers timed(2, 2, 4);
    timed.record_times();
    bool early = false;
    try {
        timed.completion_times(0);
    } catch (const std::logic_error&) {
        early = true;
    }
    check(early, "times cannot be read before finish");

    for (int i = 0; i < 10; ++i) {
        timed.submit(cancel);
    }
    timed.submit(second);
    timed.finish();
    const auto& first_times = timed.completion_times(0);
    check(first_times.size() == 10 && timed.completion_times(1).size() == 1, "one time per command on each worker");
    check(std::is_sorted(first_times.begin(), first_times.end()), "times are in processing order");

    SymbolWorkers plain(2, 1);
    plain.submit(cancel);
    bool late = false;
    try {
        plain.record_times();
    } catch (const std::logic_error&) {
        late = true;
    }
    check(late, "recording cannot start after submit");
    plain.finish();
    check(plain.completion_times(0).empty(), "nothing recorded by default");

    std::cout << "failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
