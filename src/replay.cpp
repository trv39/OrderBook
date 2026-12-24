#include "replay.hpp"

#include <stdexcept>

namespace ob {

std::uint64_t parse_fixed(const std::string& text, int decimals) {
    std::uint64_t value = 0;
    int after = -1;
    bool any = false;
    for (char c : text) {
        if (c == '.' && after < 0) {
            after = 0;
            continue;
        }
        if (c < '0' || c > '9') {
            throw std::invalid_argument("bad number: " + text);
        }
        any = true;
        if (after >= decimals) {
            if (c != '0') {
                throw std::invalid_argument("too many decimals: " + text);
            }
            continue;
        }
        value = value * 10 + static_cast<std::uint64_t>(c - '0');
        if (after >= 0) {
            ++after;
        }
    }
    if (!any) {
        throw std::invalid_argument("empty number");
    }
    for (int i = after < 0 ? 0 : after; i < decimals; ++i) {
        value *= 10;
    }
    return value;
}

namespace {

std::string quoted(const std::string& line, std::size_t& at) {
    const auto open = line.find('"', at);
    const auto close = open == std::string::npos ? open : line.find('"', open + 1);
    if (close == std::string::npos) {
        throw std::invalid_argument("cut off line");
    }
    at = close + 1;
    return line.substr(open + 1, close - open - 1);
}

Levels parse_levels(const std::string& line, const std::string& key) {
    auto at = line.find(key);
    if (at == std::string::npos) {
        throw std::invalid_argument("missing " + key);
    }
    at += key.size();
    Levels levels;
    while (at < line.size() && line[at] != ']') {
        const auto price = parse_fixed(quoted(line, at), 2);
        const auto quantity = parse_fixed(quoted(line, at), 6);
        levels.push_back({static_cast<Price>(price), quantity});
        at = line.find(']', at);
        if (at == std::string::npos) {
            break;
        }
        ++at;
        if (at < line.size() && line[at] == ',') {
            ++at;
        }
    }
    if (at >= line.size()) {
        throw std::invalid_argument("cut off line");
    }
    return levels;
}

}

Recording load_recording(std::istream& input) {
    Recording recording;
    std::string line;
    std::size_t number = 0;
    while (std::getline(input, line)) {
        ++number;
        try {
            const std::int64_t ms = std::stoll(line);
            if (number == 1) {
                recording.first_ms = ms;
            }
            recording.last_ms = ms;

            std::size_t symbol = 0;
            if (line.find("\"stream\":\"ethusdt@") != std::string::npos) {
                symbol = 1;
            } else if (line.find("\"stream\":\"btcusdt@") == std::string::npos) {
                throw std::invalid_argument("unknown stream");
            }

            if (line.find("@aggTrade\"") != std::string::npos) {
                ++recording.trade_messages;
                continue;
            }
            recording.snapshots.push_back(
                {symbol, parse_levels(line, "\"bids\":["), parse_levels(line, "\"asks\":[")});
        } catch (const std::exception& error) {
            throw std::runtime_error("line " + std::to_string(number) + ": " + error.what());
        }
    }
    return recording;
}

void BookMirror::remove_changed(Side_& side, const Levels& wanted, ReplayCounts& counts) {
    const std::map<Price, Quantity> target(wanted.begin(), wanted.end());
    for (auto it = side.begin(); it != side.end();) {
        const auto found = target.find(it->first);
        if (found != target.end() && found->second == it->second.quantity) {
            ++it;
            continue;
        }
        ++counts.cancels;
        if (!book_.cancel(it->second.id)) {
            ++counts.failed_cancels;
        }
        it = side.erase(it);
    }
}

void BookMirror::add_missing(Side_& side, Side which, const Levels& wanted, ReplayCounts& counts) {
    for (const auto& [price, quantity] : wanted) {
        if (quantity == 0 || side.count(price) != 0) {
            continue;
        }
        const OrderId id = next_id_++;
        ++counts.adds;
        counts.unexpected_trades += book_.add_limit({id, which, OrderType::Limit, price, quantity}).size();
        side[price] = {id, quantity};
    }
}

void BookMirror::apply(const Snapshot& snapshot, ReplayCounts& counts) {
    remove_changed(bids_, snapshot.bids, counts);
    remove_changed(asks_, snapshot.asks, counts);
    add_missing(bids_, Side::Buy, snapshot.bids, counts);
    add_missing(asks_, Side::Sell, snapshot.asks, counts);
}

}
