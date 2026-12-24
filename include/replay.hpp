#pragma once

#include <cstddef>
#include <cstdint>
#include <istream>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "order_book.hpp"

namespace ob {

using Levels = std::vector<std::pair<Price, Quantity>>;

struct Snapshot {
    std::size_t symbol{};
    Levels bids;
    Levels asks;
};

struct Recording {
    std::vector<Snapshot> snapshots;
    std::size_t trade_messages{0};
    std::int64_t first_ms{0};
    std::int64_t last_ms{0};
};

struct ReplayCounts {
    std::size_t adds{0};
    std::size_t cancels{0};
    std::size_t failed_cancels{0};
    std::size_t unexpected_trades{0};
};

std::uint64_t parse_fixed(const std::string& text, int decimals);

Recording load_recording(std::istream& input);

class BookMirror {
public:
    void apply(const Snapshot& snapshot, ReplayCounts& counts);

private:
    struct Resting {
        OrderId id{};
        Quantity quantity{};
    };

    using Side_ = std::map<Price, Resting>;

    void remove_changed(Side_& side, const Levels& wanted, ReplayCounts& counts);
    void add_missing(Side_& side, Side which, const Levels& wanted, ReplayCounts& counts);

    OrderBook book_;
    OrderId next_id_{1};
    Side_ bids_;
    Side_ asks_;
};

}
