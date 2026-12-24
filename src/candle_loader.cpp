#include "candle_loader.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace ob {

namespace {

bool is_digit(char c) {
    return c >= '0' && c <= '9';
}

std::int64_t parse_whole(const std::string& text) {
    if (text.empty() || text.size() > 18 || !std::all_of(text.begin(), text.end(), is_digit)) {
        throw std::runtime_error("bad whole number: " + text);
    }
    return std::stoll(text);
}

Price parse_price(const std::string& text) {
    const auto dot = text.find('.');
    const std::string whole = text.substr(0, dot);
    std::string decimals = dot == std::string::npos ? "" : text.substr(dot + 1);
    if (whole.size() > 15 || !std::all_of(decimals.begin(), decimals.end(), is_digit)) {
        throw std::runtime_error("bad price: " + text);
    }
    while (decimals.size() > 2 && decimals.back() == '0') {
        decimals.pop_back();
    }
    if (decimals.size() > 2) {
        throw std::runtime_error("price needs more than 2 decimals: " + text);
    }
    decimals.resize(2, '0');
    const Price ticks = parse_whole(whole) * 100 + parse_whole(decimals);
    if (ticks <= 0) {
        throw std::runtime_error("price must be above 0: " + text);
    }
    return ticks;
}

double parse_volume(const std::string& text) {
    std::size_t used = 0;
    double value = 0.0;
    try {
        value = std::stod(text, &used);
    } catch (const std::exception&) {
        throw std::runtime_error("bad volume: " + text);
    }
    if (used != text.size() || !std::isfinite(value) || value < 0.0) {
        throw std::runtime_error("bad volume: " + text);
    }
    return value;
}

std::int64_t parse_day(const std::string& text) {
    const std::int64_t stamp = parse_whole(text);
    const std::int64_t per_second = stamp >= 100000000000000 ? 1000000 : 1000;
    const std::int64_t per_day = 86400 * per_second;
    if (stamp % per_day != 0) {
        throw std::runtime_error("open time is not the start of a day: " + text);
    }
    return stamp / per_day;
}

Candle parse_line(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;
    while (std::getline(stream, field, ',')) {
        fields.push_back(field);
    }
    if (fields.size() != 12) {
        throw std::runtime_error("expected 12 columns");
    }
    const Candle candle{parse_day(fields[0]),
                        parse_price(fields[1]),
                        parse_price(fields[2]),
                        parse_price(fields[3]),
                        parse_price(fields[4]),
                        parse_volume(fields[5])};
    if (candle.low > std::min(candle.open, candle.close) ||
        candle.high < std::max(candle.open, candle.close)) {
        throw std::runtime_error("open or close is outside low to high");
    }
    return candle;
}

}

std::vector<Candle> load_candles(const std::string& folder, const std::string& symbol) {
    const std::string prefix = symbol + "-1d-";
    std::vector<std::filesystem::path> files;
    for (const auto& entry : std::filesystem::directory_iterator(folder)) {
        const auto name = entry.path().filename().string();
        if (name.rfind(prefix, 0) == 0 && entry.path().extension() == ".csv") {
            files.push_back(entry.path());
        }
    }
    if (files.empty()) {
        throw std::runtime_error("no files for " + symbol + " in " + folder);
    }
    std::sort(files.begin(), files.end());

    std::vector<Candle> candles;
    for (const auto& file : files) {
        std::ifstream input(file);
        if (!input) {
            throw std::runtime_error("cannot open " + file.string());
        }
        std::string line;
        std::size_t number = 0;
        while (std::getline(input, line)) {
            ++number;
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            try {
                const Candle candle = parse_line(line);
                if (!candles.empty() && candle.day != candles.back().day + 1) {
                    throw std::runtime_error("day is missing, repeated or out of order");
                }
                candles.push_back(candle);
            } catch (const std::runtime_error& error) {
                throw std::runtime_error(file.filename().string() + " line " +
                                         std::to_string(number) + ": " + error.what());
            }
        }
    }
    return candles;
}

}
