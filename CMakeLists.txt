cmake_minimum_required(VERSION 3.16)
project(orderbook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(check src/main.cpp)
target_include_directories(check PRIVATE include)
target_compile_options(check PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_matching tests/test_matching.cpp src/order_book.cpp)
target_include_directories(test_matching PRIVATE include)
target_compile_options(test_matching PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_rejects tests/test_rejects.cpp src/order_book.cpp)
target_include_directories(test_rejects PRIVATE include)
target_compile_options(test_rejects PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_cancel tests/test_cancel.cpp src/order_book.cpp)
target_include_directories(test_cancel PRIVATE include)
target_compile_options(test_cancel PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_market tests/test_market.cpp src/order_book.cpp)
target_include_directories(test_market PRIVATE include)
target_compile_options(test_market PRIVATE -Wall -Wextra -Wpedantic)

find_package(Threads REQUIRED)
add_executable(test_threads tests/test_threads.cpp src/order_book.cpp)
target_include_directories(test_threads PRIVATE include)
target_compile_options(test_threads PRIVATE -Wall -Wextra -Wpedantic -g -fsanitize=thread)
target_link_options(test_threads PRIVATE -fsanitize=thread)
target_link_libraries(test_threads PRIVATE Threads::Threads)

enable_testing()

function(add_checked_test name)
    add_executable(${name} tests/${name}.cpp ${ARGN})
    target_include_directories(${name} PRIVATE include)
    target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined)
    target_link_options(${name} PRIVATE -fsanitize=address,undefined)
    add_test(NAME ${name} COMMAND ${name} WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
endfunction()

add_checked_test(test_loader src/candle_loader.cpp)
add_checked_test(test_indicators src/indicators.cpp)
add_checked_test(test_volatility src/volatility.cpp)
add_checked_test(test_bollinger src/bollinger.cpp)
add_checked_test(test_account src/order_book.cpp src/account.cpp)
add_checked_test(test_metrics src/metrics.cpp)
add_checked_test(test_backtest src/order_book.cpp src/account.cpp src/indicators.cpp src/volatility.cpp
                 src/bollinger.cpp src/strategy.cpp src/backtest.cpp)

foreach(name test_matching test_rejects test_cancel test_market test_threads)
    add_test(NAME ${name} COMMAND ${name})
endforeach()

get_property(all_tests DIRECTORY PROPERTY TESTS)
set_tests_properties(${all_tests} PROPERTIES FAIL_REGULAR_EXPRESSION "FAIL")

add_executable(run_backtest src/run_backtest.cpp src/candle_loader.cpp src/order_book.cpp src/account.cpp
               src/indicators.cpp src/volatility.cpp src/bollinger.cpp src/strategy.cpp src/backtest.cpp
               src/metrics.cpp)
target_include_directories(run_backtest PRIVATE include)
target_compile_options(run_backtest PRIVATE -O2 -Wall -Wextra -Wpedantic)

add_executable(bench_orders bench/bench_orders.cpp src/order_book.cpp)
target_include_directories(bench_orders PRIVATE include)
target_compile_options(bench_orders PRIVATE -O2 -Wall -Wextra -Wpedantic)
target_link_libraries(bench_orders PRIVATE Threads::Threads)

add_checked_test(test_exposure src/order_book.cpp src/account.cpp src/indicators.cpp src/volatility.cpp
                 src/bollinger.cpp src/strategy.cpp src/backtest.cpp)

add_executable(test_sharded tests/test_sharded.cpp src/order_book.cpp)
target_include_directories(test_sharded PRIVATE include)
target_compile_options(test_sharded PRIVATE -Wall -Wextra -Wpedantic -g -fsanitize=thread)
target_link_options(test_sharded PRIVATE -fsanitize=thread)
target_link_libraries(test_sharded PRIVATE Threads::Threads)
add_test(NAME test_sharded COMMAND test_sharded)

set_tests_properties(test_exposure test_sharded PROPERTIES FAIL_REGULAR_EXPRESSION "FAIL")

add_executable(run_fair src/run_fair.cpp src/candle_loader.cpp src/order_book.cpp src/account.cpp
               src/indicators.cpp src/volatility.cpp src/bollinger.cpp src/strategy.cpp src/backtest.cpp
               src/metrics.cpp)
target_include_directories(run_fair PRIVATE include)
target_compile_options(run_fair PRIVATE -O2 -Wall -Wextra -Wpedantic)

add_executable(bench_sharded bench/bench_sharded.cpp src/order_book.cpp)
target_include_directories(bench_sharded PRIVATE include)
target_compile_options(bench_sharded PRIVATE -O2 -Wall -Wextra -Wpedantic)
target_link_libraries(bench_sharded PRIVATE Threads::Threads)

foreach(name test_workers test_timing)
    add_executable(${name} tests/${name}.cpp src/order_book.cpp)
    target_include_directories(${name} PRIVATE include)
    target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic -g -fsanitize=thread)
    target_link_options(${name} PRIVATE -fsanitize=thread)
    target_link_libraries(${name} PRIVATE Threads::Threads)
    add_test(NAME ${name} COMMAND ${name})
endforeach()

add_checked_test(test_replay src/order_book.cpp src/replay.cpp)

set_tests_properties(test_workers test_timing test_replay PROPERTIES FAIL_REGULAR_EXPRESSION "FAIL")

add_executable(run_replay src/run_replay.cpp src/replay.cpp src/order_book.cpp)
target_include_directories(run_replay PRIVATE include)
target_compile_options(run_replay PRIVATE -O2 -Wall -Wextra -Wpedantic)

foreach(name bench_workers bench_latency)
    add_executable(${name} bench/${name}.cpp src/order_book.cpp)
    target_include_directories(${name} PRIVATE include)
    target_compile_options(${name} PRIVATE -O2 -Wall -Wextra -Wpedantic)
    target_link_libraries(${name} PRIVATE Threads::Threads)
endforeach()

add_checked_test(test_slippage src/order_book.cpp src/account.cpp src/indicators.cpp src/volatility.cpp
                 src/bollinger.cpp src/strategy.cpp src/backtest.cpp)
set_tests_properties(test_slippage PROPERTIES FAIL_REGULAR_EXPRESSION "FAIL")

add_executable(run_slippage src/run_slippage.cpp src/candle_loader.cpp src/order_book.cpp src/account.cpp
               src/indicators.cpp src/volatility.cpp src/bollinger.cpp src/strategy.cpp src/backtest.cpp
               src/metrics.cpp)
target_include_directories(run_slippage PRIVATE include)
target_compile_options(run_slippage PRIVATE -O2 -Wall -Wextra -Wpedantic)
