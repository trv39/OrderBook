#include "replay.hpp"

#include <iostream>
#include <sstream>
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

    check(parse_fixed("47141.82000000", 2) == 4714182 && parse_fixed("0.00011000", 6) == 110 &&
              parse_fixed("5", 2) == 500,
          "decimal text becomes whole numbers");

    bool threw = false;
    try {
        parse_fixed("1.005", 2);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    check(threw, "extra decimals are rejected");

    std::istringstream input(
        "1000 {\"stream\":\"btcusdt@depth20@100ms\",\"data\":{\"lastUpdateId\":1,"
        "\"bids\":[[\"100.00\",\"1.5\"],[\"99.00\",\"2\"]],\"asks\":[[\"101.00\",\"3\"]]}}\n"
        "1100 {\"stream\":\"ethusdt@aggTrade\",\"data\":{\"p\":\"1.00\"}}\n"
        "1500 {\"stream\":\"ethusdt@depth20@100ms\",\"data\":{\"lastUpdateId\":2,\"bids\":[],\"asks\":[]}}\n");
    const Recording recording = load_recording(input);
    check(recording.snapshots.size() == 2 && recording.trade_messages == 1, "lines are sorted by type");
    check(recording.snapshots[0].bids.size() == 2 && recording.snapshots[0].asks.size() == 1 &&
              recording.snapshots[0].bids[1].first == 9900 && recording.snapshots[0].bids[1].second == 2000000,
          "price levels are read");
    check(recording.snapshots[1].symbol == 1 && recording.snapshots[1].bids.empty() &&
              recording.last_ms - recording.first_ms == 500,
          "symbol, empty side and time are read");

    BookMirror mirror;
    ReplayCounts counts;
    mirror.apply(recording.snapshots[0], counts);
    check(counts.adds == 3 && counts.cancels == 0, "first snapshot only adds");
    mirror.apply(recording.snapshots[0], counts);
    check(counts.adds == 3 && counts.cancels == 0, "same snapshot changes nothing");

    mirror.apply({0, {{10000, 7}}, {{10100, 3000000}}}, counts);
    check(counts.adds == 4 && counts.cancels == 2, "changed and removed levels are updated");

    mirror.apply({0, {{9000, 1}}, {{9500, 1}}}, counts);
    check(counts.failed_cancels == 0 && counts.unexpected_trades == 0, "price jump causes no false trade");

    bool cut = false;
    std::istringstream broken("1000 {\"stream\":\"btcusdt@depth20@100ms\",\"data\":{\"bids\":[[\"1.00\",\"1\"]");
    try {
        load_recording(broken);
    } catch (const std::runtime_error&) {
        cut = true;
    }
    check(cut, "cut off line is reported");

    std::cout << "failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
