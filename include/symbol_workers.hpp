#pragma once

#include <condition_variable>
#include <chrono>
#include <cstddef>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

#include "order_book.hpp"

namespace ob {

enum class CommandType { Limit, Market, Cancel };

struct Command {
    CommandType type{};
    std::size_t symbol{};
    Order order{};
};

struct WorkerTotals {
    std::size_t cancels_ok{0};
    std::size_t rejected{0};
    Quantity filled{0};
};

class SymbolWorkers {
public:
    SymbolWorkers(std::size_t symbols, std::size_t workers, std::size_t batch = 256)
        : symbols_(symbols), batch_(batch), books_(symbols) {
        if (symbols == 0 || workers == 0 || batch == 0) {
            throw std::invalid_argument("symbols, workers and batch must be above 0");
        }
        for (auto& book : books_) {
            book = std::make_unique<OrderBook>();
        }
        for (std::size_t w = 0; w < workers; ++w) {
            workers_.push_back(std::make_unique<Worker>());
        }
        for (auto& worker : workers_) {
            worker->thread = std::thread(&SymbolWorkers::run, this, std::ref(*worker));
        }
    }

    SymbolWorkers(const SymbolWorkers&) = delete;
    SymbolWorkers& operator=(const SymbolWorkers&) = delete;

    ~SymbolWorkers() { finish(); }

    void record_times() {
        if (submitted_ || finished_) {
            throw std::logic_error("record_times must be called first");
        }
        record_ = true;
    }

    const std::vector<std::chrono::steady_clock::time_point>& completion_times(std::size_t worker) const {
        if (!finished_) {
            throw std::logic_error("call finish first");
        }
        return workers_.at(worker)->times;
    }

    void submit(const Command& command) {
        if (finished_) {
            throw std::logic_error("submit after finish");
        }
        if (command.symbol >= symbols_) {
            throw std::out_of_range("unknown symbol");
        }
        Worker& worker = *workers_[command.symbol % workers_.size()];
        worker.pending.push_back(command);
        submitted_ = true;
        if (worker.pending.size() >= batch_) {
            send(worker);
        }
    }

    WorkerTotals finish() {
        if (!finished_) {
            finished_ = true;
            for (auto& worker : workers_) {
                send(*worker);
                {
                    std::lock_guard<std::mutex> lock(worker->mutex);
                    worker->done = true;
                }
                worker->ready.notify_one();
            }
            for (auto& worker : workers_) {
                worker->thread.join();
                totals_.cancels_ok += worker->totals.cancels_ok;
                totals_.rejected += worker->totals.rejected;
                totals_.filled += worker->totals.filled;
            }
        }
        return totals_;
    }

private:
    struct Worker {
        std::vector<Command> pending;
        std::vector<Command> inbox;
        std::mutex mutex;
        std::condition_variable ready;
        bool done{false};
        WorkerTotals totals;
        std::thread thread;
        std::vector<std::chrono::steady_clock::time_point> times;
    };

    void send(Worker& worker) {
        if (worker.pending.empty()) {
            return;
        }
        {
            std::lock_guard<std::mutex> lock(worker.mutex);
            worker.inbox.insert(worker.inbox.end(), worker.pending.begin(), worker.pending.end());
        }
        worker.pending.clear();
        worker.ready.notify_one();
    }

    void run(Worker& worker) {
        std::vector<Command> work;
        for (;;) {
            {
                std::unique_lock<std::mutex> lock(worker.mutex);
                worker.ready.wait(lock, [&] { return worker.done || !worker.inbox.empty(); });
                if (worker.inbox.empty()) {
                    return;
                }
                work.swap(worker.inbox);
            }
            for (const Command& command : work) {
                apply(command, worker.totals);
                if (record_) {
                    worker.times.push_back(std::chrono::steady_clock::now());
                }
            }
            work.clear();
        }
    }

    void apply(const Command& command, WorkerTotals& totals) {
        OrderBook& book = *books_[command.symbol];
        try {
            if (command.type == CommandType::Cancel) {
                if (book.cancel(command.order.id)) {
                    ++totals.cancels_ok;
                }
                return;
            }
            const auto trades = command.type == CommandType::Limit ? book.add_limit(command.order)
                                                                   : book.add_market(command.order);
            for (const Trade& trade : trades) {
                totals.filled += trade.quantity;
            }
        } catch (const std::invalid_argument&) {
            ++totals.rejected;
        }
    }

    std::size_t symbols_;
    std::size_t batch_;
    bool finished_{false};
    bool record_{false};
    bool submitted_{false};
    WorkerTotals totals_;
    std::vector<std::unique_ptr<OrderBook>> books_;
    std::vector<std::unique_ptr<Worker>> workers_;
};

}
