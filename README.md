# Order Book Simulator and Backtester (C++17)

A limit order book with price-time priority, multithreaded processing, a backtester, and replay of recorded Binance data.

## Build and test

    cmake -S . -B build
    cmake --build build
    ctest --test-dir build

## Run

    ./build/run_backtest
    ./build/run_fair
    ./build/bench_orders
    ./build/bench_sharded
    ./build/bench_workers
    ./build/bench_latency

Run from the project folder. The backtests need Binance spot daily candle files for BTCUSDT and ETHUSDT in data/raw.

## Record and replay market data

    python3 -m venv .venv
    .venv/bin/pip install websockets
    .venv/bin/python tools/record.py 300
    ./build/run_replay data/live/YOUR_FILE.jsonl

A 300 second recording gave 5805 snapshots and 58068 adds and cancels, with no failed cancels or unexpected trades.

## Throughput (Apple Silicon, 1M synthetic requests, 8 symbols, median of 5)

* Single thread: 14.5M requests per second
* One thread per symbol, 8 workers, batch 256: 68.4M requests per second

## P99 latency (200K synthetic requests, 8 symbols, median of 5)

* 100K per second, 1 worker, batch 1: 6.2 microseconds
* 1M per second, 1 worker, batch 1: 10.1 microseconds
* 5M per second, 4 workers, batch 1: 55.8 microseconds

Larger batches raise throughput but can add delay. Throughput and latency above use different batch sizes.

## Backtest results (May 2021 to November 2026, 0.1% fee)

Each line shows return, max drawdown, Sharpe.

BTC

* Strategy: -21.59%, 32.08%, -0.11
* Full buy and hold: 3.11%, 76.63%, 0.28
* Buy and hold with the same average investment (21.95%): 0.68%, 20.01%, 0.07

ETH

* Strategy: -39.42%, 53.09%, -0.17
* Full buy and hold: -40.05%, 79.30%, 0.24
* Buy and hold with the same average investment (22.97%): -9.20%, 27.01%, -0.03

The strategy does worse than the same size buy and hold. Its smaller drawdown against full buy and hold comes from investing less.

## Limits

Backtest fills are artificial. Slippage is an assumed setting, off by default. Replay copies the top 20 price levels, not individual orders, from a saved file. Benchmarks use synthetic orders.

The data files are not included. The test_loader test and the backtests need them in data/raw.

To download the daily candle data (Python 3, no extra packages):

    python3 tools/download.py

## Slippage test

Run ./build/run_slippage. Strategy return at 0%, 0.05% and 0.1% assumed slippage:

* BTC: -21.59%, -38.51%, -43.72%
* ETH: -39.42%, -42.51%, -45.81%
