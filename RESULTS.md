# Results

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

## Raw test output
```
ALL TESTS PASSED
```
