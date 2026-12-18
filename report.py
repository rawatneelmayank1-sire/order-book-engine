"""Runs tests + benchmarks on THIS machine and writes the real numbers into RESULTS.md and README.md."""
import datetime, os, re, statistics, subprocess, sys

os.chdir(os.path.dirname(os.path.abspath(__file__)))
FLAGS = ["-std=c++17", "-Wall", "-Wextra"]


def sh(cmd):
    return subprocess.run(cmd, capture_output=True, text=True)


def build(src, out, opt):
    r = sh(["g++", *FLAGS, opt, "-o", out, src])
    if r.returncode != 0:
        sys.exit("compile failed:\n" + r.stderr)


def first(cmd, default="unknown"):
    try:
        return sh(cmd).stdout.strip().splitlines()[0]
    except Exception:
        return default


def cpu_name():
    try:
        for line in open("/proc/cpuinfo"):
            if line.startswith("model name"):
                return line.split(":", 1)[1].strip()
    except Exception:
        pass
    return "unknown"


def ram():
    try:
        for line in open("/proc/meminfo"):
            if line.startswith("MemTotal"):
                return f"{int(line.split()[1]) / 1024 / 1024:.1f} GB"
    except Exception:
        pass
    return "unknown"


def os_name():
    try:
        for line in open("/etc/os-release"):
            if line.startswith("PRETTY_NAME="):
                return line.split("=", 1)[1].strip().strip('"')
    except Exception:
        pass
    return "unknown"


def parse_bench(text):
    m1 = re.search(r"throughput:\s*(\d+)\s*ops/sec", text)
    m2 = re.search(r"p50=(\d+)\s+p99=(\d+)\s+p99\.9=(\d+)", text)
    if not (m1 and m2):
        sys.exit("could not read benchmark output:\n" + text)
    return dict(ops=int(m1.group(1)), p50=int(m2.group(1)), p99=int(m2.group(2)), p999=int(m2.group(3)))


print("building...")
build("test_order_book.cpp", ".build_test", "-O2")
build("bench.cpp", ".build_bench_O2", "-O2")
build("bench.cpp", ".build_bench_O0", "-O0")

print("running tests...")
t = sh(["./.build_test"])
tests_ok = t.returncode == 0
print(t.stdout.strip())

print("running benchmark (-O2) 3 times...")
o2 = []
for i in range(3):
    r = sh(["./.build_bench_O2"])
    o2.append(parse_bench(r.stdout))
    print(f"  run {i + 1}: {o2[-1]}")
print("running benchmark (-O0) once...")
o0 = parse_bench(sh(["./.build_bench_O0"]).stdout)
print(f"  {o0}")

med = {k: int(statistics.median(r[k] for r in o2)) for k in o2[0]}
speedup = med["ops"] / o0["ops"] if o0["ops"] else 0

machine = (f"CPU: {cpu_name()}\n- Cores visible: {os.cpu_count()}\n- RAM: {ram()}\n"
           f"- OS: {os_name()}\n- Compiler: {first(['g++', '--version'])}")
today = datetime.date.today().isoformat()

block = f"""**Measured on:** {today}
- {machine}

| Metric (median of 3 runs, `-O2`) | Value |
|---|---|
| Unit tests | {"ALL PASSED" if tests_ok else "FAILED"} |
| Throughput | **{med['ops']:,} operations/sec** |
| Latency p50 (typical) | **{med['p50']} ns** |
| Latency p99 | {med['p99']} ns |
| Latency p99.9 | {med['p999']} ns |

Compiler optimization matters: `-O0` (no optimization) gave {o0['ops']:,} ops/sec,
so `-O2` is **{speedup:.1f}x faster**.

Workload: 2,000,000 random operations (80% new limit orders, 20% cancels), prices between 9900 and 10100 ticks,
quantities 1 to 100, fixed random seed (42) so the run is repeatable.
Latency is measured around every single operation with `std::chrono::steady_clock`
(this clock call itself costs roughly 20-30 ns, so real latency is slightly lower).
Numbers on a shared cloud VM are noisy; run `make report` again to see the spread."""

with open("RESULTS.md", "w") as f:
    f.write("# Results\n\n" + block + "\n\n## Raw test output\n```\n" + t.stdout.strip() + "\n```\n")

readme = open("README.md").read()
new = re.sub(r"<!--RESULTS_START-->.*?<!--RESULTS_END-->",
             lambda m: "<!--RESULTS_START-->\n" + block + "\n<!--RESULTS_END-->", readme, flags=re.S)
open("README.md", "w").write(new)

for f in (".build_test", ".build_bench_O2", ".build_bench_O0"):
    os.remove(f)
print("\nDONE. README.md and RESULTS.md now contain your real numbers.")
sys.exit(0 if tests_ok else 1)
