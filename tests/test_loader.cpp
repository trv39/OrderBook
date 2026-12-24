#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

#include "candle_loader.hpp"

using namespace ob;
namespace fs = std::filesystem;

namespace {

int failures = 0;

void check(bool passed, const std::string& name) {
    std::cout << (passed ? "PASS " : "FAIL ") << name << '\n';
    if (!passed) {
        ++failures;
    }
}

std::string row(const std::string& time, const std::string& open, const std::string& high,
                const std::string& low, const std::string& close) {
    return time + "," + open + "," + high + "," + low + "," + close + ",5.5,0,0,0,0,0,0\n";
}

fs::path make_folder(const std::string& contents) {
    const auto folder = fs::temp_directory_path() / "ob_loader_test";
    fs::remove_all(folder);
    fs::create_directories(folder);
    std::ofstream(folder / "TEST-1d-2021-01.csv") << contents;
    return folder;
}

void rejects(const std::string& contents, const std::string& name) {
    const auto folder = make_folder(contents);
    bool thrown = false;
    try {
        load_candles(folder.string(), "TEST");
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    check(thrown, name);
}

void small_files() {
    const std::string first = row("1609459200000", "10.50", "12.00000000", "9.99", "11.00");
    const std::string second = row("1609545600000000", "11.00", "11.00", "11.00", "11.00");
    const auto candles = load_candles(make_folder(first + second).string(), "TEST");
    check(candles.size() == 2 && candles[1].day == candles[0].day + 1, "reads both time units");
    check(candles[0].open == 1050 && candles[0].high == 1200 && candles[0].low == 999 &&
              candles[0].close == 1100,
          "prices become ticks");

    rejects(first + row("1609632000000", "11.00", "11.00", "11.00", "11.00"), "rejects missing day");
    rejects(first + first, "rejects repeated day");
    rejects(row("1609459200000", "10.001", "12.00", "9.00", "11.00"), "rejects third decimal");
    rejects(row("1609459200000", "10.00", "9.00", "12.00", "11.00"), "rejects high below low");
    rejects(row("1609459200000", "abc", "12.00", "9.00", "11.00"), "rejects unreadable price");
    rejects("1609459200000,10.00\n", "rejects wrong column count");
}

void real_data(const std::string& symbol, Price first_close, Price last_close) {
    const auto candles = load_candles("data/raw", symbol);
    std::cout << symbol << " rows " << candles.size() << '\n';
    check(candles.size() == 2160, symbol + " has 2160 days");
    check(candles.front().close == first_close && candles.back().close == last_close,
          symbol + " first and last close");
}

}

int main() {
    try {
        small_files();
        real_data("BTCUSDT", 2933169, 5961276);
        real_data("ETHUSDT", 72891, 166549);
    } catch (const std::exception& error) {
        std::cout << "FAIL " << error.what() << '\n';
        ++failures;
    }
    std::cout << "failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
