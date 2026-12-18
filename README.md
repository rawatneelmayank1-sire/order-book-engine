# Limit Order Book & Matching Engine (C++17)

A from-scratch **limit order book** with a **price-time priority matching engine**, the core component
of every stock and crypto exchange. Written in C++17, single header, no dependencies,
with unit tests and a reproducible benchmark.

## What is an order book? (the 30-second version)
An exchange keeps two lists:
- **Bids**: people who want to **buy**, with the price they will pay.
- **Asks**: people who want to **sell**, with the price they want.

When the best bid is greater than or equal to the best ask, a **trade** happens.
The matching rules are:
1. **Price priority**: a better price always goes first (highest bid, lowest ask).
2. **Time priority**: at the same price, whoever arrived first goes first (FIFO).
3. A trade executes at the **resting order's price** (the one already in the book).

## What this engine supports
| Operation | Behavior |
|---|---|
| `add(id, side, price, qty)` | Limit order. Matches immediately against the opposite side if prices cross; the unfilled remainder rests in the book. |
| `cancel(id)` | Removes a resting order in O(log n) (hash-map lookup + level erase). |
| `best_bid()`, `best_ask()` | Top of book. |

Partial fills, multi-level sweeps, and FIFO within a price level are all handled and tested.

## Design
- `std::map` of price -> `std::list` of orders (FIFO queue) for each side. Bids use a descending comparator so `begin()` is always the best price.
- `std::unordered_map` from order id -> iterator into the list, so a cancel never scans the book.
- Prices are **integers (ticks)**, never floating point, so there are no rounding errors in money.
- Header-only: all code is in [`order_book.hpp`](order_book.hpp).

## Tests
`make test` runs 7 scenarios ([`test_order_book.cpp`](test_order_book.cpp)):
resting orders without a cross, full match at maker price, partial fill with remainder resting,
time priority, price priority, multi-level sweep, and cancel (including double-cancel).

## Run it yourself
    make test      # unit tests
    make bench     # benchmark
    make report    # tests + benchmark + writes the numbers below into this README

## Results
<!--RESULTS_START-->
**Measured on:** 2026-12-18
- CPU: AMD EPYC 9V45 96-Core Processor
- Cores visible: 4
- RAM: 15.6 GB
- OS: Ubuntu 26.04.1 LTS
- Compiler: g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0

| Metric (median of 3 runs, `-O2`) | Value |
|---|---|
| Unit tests | ALL PASSED |
| Throughput | **4,299,708 operations/sec** |
| Latency p50 (typical) | **100 ns** |
| Latency p99 | 891 ns |
| Latency p99.9 | 1542 ns |

Compiler optimization matters: `-O0` (no optimization) gave 1,464,177 ops/sec,
so `-O2` is **2.9x faster**.

Workload: 2,000,000 random operations (80% new limit orders, 20% cancels), prices between 9900 and 10100 ticks,
quantities 1 to 100, fixed random seed (42) so the run is repeatable.
Latency is measured around every single operation with `std::chrono::steady_clock`
(this clock call itself costs roughly 20-30 ns, so real latency is slightly lower).
Numbers on a shared cloud VM are noisy; run `make report` again to see the spread.
<!--RESULTS_END-->

## Known limitations (honest section)
- `std::map` and `std::list` allocate memory per order, which is slow and cache-unfriendly. This is the baseline on purpose.
- Single-threaded, no networking, only limit orders (no market/IOC/FOK, no order modify).
- Latency numbers come from a general-purpose machine, not a tuned low-latency server.

## Roadmap
- [ ] Replace `std::list`/`std::map` with a memory pool and flat arrays, then publish a **before vs after** benchmark
- [ ] Market orders, IOC/FOK, modify/replace
- [ ] Market data feed handler (ITCH-style binary parser)
- [ ] Event-driven backtester + market-making strategy
