# Limit Order Book Matching Engine (C++20)

![CI](https://github.com/<your-username>/orderbook/actions/workflows/ci.yml/badge.svg)

A fast, tested limit order book, the core component of a stock exchange.
It matches buy and sell orders using **price-time priority**.

## Features
- Limit and market orders, cancel, modify (with correct priority rules)
- Price-time priority matching; trades execute at the resting order's price
- O(log P) insert, O(1) cancel via an order-id index
- 10 GoogleTest unit tests, run in CI with g++ and clang++, with and without AddressSanitizer/UBSan
- Benchmark with throughput and p50/p99/p99.9 latency

## Results
| Metric | Value |
|---|---|
| Throughput | ~4.7M ops/sec |
| Latency p50 / p99 / p99.9 | ~130 ns / ~580 ns / ~1.5 µs |

*1M random orders (~10% cancels), Release build, single thread. Re-run on your machine and update this table.*

## Build & run
```bash
cmake -B build
cmake --build build -j
ctest --test-dir build --output-on-failure   # tests
./build/orderbook_bench 1000000                # benchmark
./build/orderbook_cli                          # interactive
```
Example CLI session:
```
SELL 1 101 5
SELL 2 100 5
BUY 3 101 8
TRADE buy=3 sell=2 price=100 qty=5
TRADE buy=3 sell=1 price=101 qty=3
TOP
BID - | ASK 101
```

## Design
```
OrderBook
├── bids_  : std::map<Price, std::list<Order>, std::greater>   best bid = begin()
├── asks_  : std::map<Price, std::list<Order>, std::less>      best ask = begin()
└── index_ : std::unordered_map<OrderId, {side, price, list iterator}>
```
**Design decisions**
- **Integer prices (ticks), not `double`**: floating point can't represent 0.1 exactly, which is unacceptable for money.
- **`std::list` per price level**: FIFO order gives time priority, and list iterators stay valid when other orders are erased, so the index can point straight at an order for O(1) cancel.
- **`std::map` per side**: keeps price levels sorted. Trade-off: node-based and not cache-friendly (see roadmap).
- **Market orders never rest**: unfilled quantity is discarded (Immediate-or-Cancel behaviour).

## Roadmap (what I'm adding next)
- [ ] **Order types**: IOC and FOK limit orders
- [ ] **Multithreading**: a producer thread feeds orders through a thread-safe queue to a single matching thread; measure end-to-end latency
- [ ] **Performance**: replace `std::list` with a pooled intrusive list / flat arrays; compare against this baseline with numbers
- [ ] **Market data**: publish top-of-book and trade events through an observer/callback interface
- [ ] **Networking**: accept orders over TCP (Boost.Asio) using a simple text or binary protocol
- [ ] **Persistence**: append-only event log so the book can be replayed after a crash
- [ ] **Fuzz/property test**: random orders checked against a slow, obviously-correct reference implementation

## Project structure
```
include/orderbook/   public headers
src/                 implementation
tests/               GoogleTest unit tests
bench/               benchmark
apps/                CLI
.github/workflows/   CI
```
