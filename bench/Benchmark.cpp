// Simple throughput / latency benchmark: random orders around a mid price.
// Run: ./build/orderbook_bench [numOrders]
#include "orderbook/OrderBook.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <random>
#include <vector>

int main(int argc, char** argv) {
    const std::size_t n = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1'000'000;

    std::mt19937_64 rng(42);                                    // fixed seed = reproducible
    std::uniform_int_distribution<int> side(0, 1);
    std::uniform_int_distribution<ob::Price> price(9'950, 10'050);
    std::uniform_int_distribution<ob::Quantity> qty(1, 100);
    std::uniform_int_distribution<int> action(0, 9);

    std::vector<ob::Order> orders;
    orders.reserve(n);
    for (std::size_t i = 0; i < n; ++i)
        orders.push_back({i + 1, side(rng) ? ob::Side::Buy : ob::Side::Sell,
                          ob::OrderType::Limit, price(rng), qty(rng)});

    ob::OrderBook book;
    std::vector<double> latenciesNs;
    latenciesNs.reserve(n);
    std::size_t trades = 0, cancels = 0;

    const auto start = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < n; ++i) {
        const auto t0 = std::chrono::steady_clock::now();
        if (action(rng) == 0 && i > 0) {                        // ~10% cancels
            cancels += book.cancel(orders[rng() % i].id);
        } else {
            trades += book.submit(orders[i]).size();
        }
        const auto t1 = std::chrono::steady_clock::now();
        latenciesNs.push_back(std::chrono::duration<double, std::nano>(t1 - t0).count());
    }
    const double totalSec =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();

    std::sort(latenciesNs.begin(), latenciesNs.end());
    auto pct = [&](double p) { return latenciesNs[static_cast<std::size_t>(p * (n - 1))]; };

    std::cout << "operations     : " << n << "\n"
              << "trades         : " << trades << "\n"
              << "cancels        : " << cancels << "\n"
              << "throughput     : " << static_cast<long long>(n / totalSec) << " ops/sec\n"
              << "latency p50    : " << pct(0.50) << " ns\n"
              << "latency p99    : " << pct(0.99) << " ns\n"
              << "latency p99.9  : " << pct(0.999) << " ns\n";
}
