#include "order_book.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <random>
#include <vector>

int main() {
    const int N = 2'000'000;
    std::mt19937_64 rng(42);
    std::uniform_int_distribution<int> px(9900, 10100), qty(1, 100), coin(0, 99);
    OrderBook book;
    std::vector<double> lat;
    lat.reserve(N);
    std::vector<uint64_t> live;
    uint64_t next_id = 1;
    auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < N; i++) {
        auto s = std::chrono::steady_clock::now();
        if (coin(rng) < 20 && !live.empty()) {          // 20% cancels
            size_t k = rng() % live.size();
            book.cancel(live[k]);
            live[k] = live.back(); live.pop_back();
        } else {
            uint64_t id = next_id++;
            Side side = (rng() & 1) ? Side::Buy : Side::Sell;
            book.add(id, side, px(rng), qty(rng));
            live.push_back(id);
        }
        auto e = std::chrono::steady_clock::now();
        lat.push_back(std::chrono::duration<double, std::nano>(e - s).count());
    }
    double total = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::sort(lat.begin(), lat.end());
    auto pct = [&](double p) { return lat[(size_t)(p * (lat.size() - 1))]; };
    std::printf("ops: %d  time: %.2fs  throughput: %.0f ops/sec\n", N, total, N / total);
    std::printf("latency ns  p50=%.0f  p99=%.0f  p99.9=%.0f\n", pct(0.5), pct(0.99), pct(0.999));
}
