CXX ?= g++
FLAGS = -std=c++17 -O2 -Wall -Wextra

.PHONY: test bench report clean

test:
	$(CXX) $(FLAGS) -o test_ob test_order_book.cpp
	./test_ob

bench:
	$(CXX) $(FLAGS) -o bench_ob bench.cpp
	./bench_ob

# One command: runs tests + benchmarks and writes the results into README.md and RESULTS.md
report:
	python3 report.py

clean:
	rm -f test_ob bench_ob .build_*
