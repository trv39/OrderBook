#include <algorithm>
#include <chrono>
#include <cstdio>
#include <exception>
#include <fstream>
#include <vector>

#include "replay.hpp"

int main(int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: run_replay <recording file>\n");
        return 1;
    }
    try {
        std::ifstream input(argv[1]);
        if (!input) {
            std::fprintf(stderr, "cannot open %s\n", argv[1]);
            return 1;
        }
        const ob::Recording recording = ob::load_recording(input);

        ob::ReplayCounts counts;
        std::vector<double> times;
        for (int run = 0; run < 5; ++run) {
            ob::BookMirror books[2];
            counts = {};
            const auto begin = std::chrono::steady_clock::now();
            for (const ob::Snapshot& snapshot : recording.snapshots) {
                books[snapshot.symbol].apply(snapshot, counts);
            }
            times.push_back(std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count());
        }
        std::sort(times.begin(), times.end());
        const double seconds = times[2];
        const auto operations = counts.adds + counts.cancels;

        std::printf("recorded_seconds %.1f\n", static_cast<double>(recording.last_ms - recording.first_ms) / 1000.0);
        std::printf("snapshots %zu\n", recording.snapshots.size());
        std::printf("trade_messages %zu\n", recording.trade_messages);
        std::printf("adds %zu\ncancels %zu\n", counts.adds, counts.cancels);
        std::printf("failed_cancels %zu\nunexpected_trades %zu\n", counts.failed_cancels, counts.unexpected_trades);
        std::printf("replay_ms %.2f\n", seconds * 1000.0);
        std::printf("book_operations_per_sec %.0f\n", seconds > 0 ? operations / seconds : 0.0);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "error: %s\n", error.what());
        return 1;
    }
    return 0;
}
