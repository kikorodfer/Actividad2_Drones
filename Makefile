CXX ?= g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra
HDR = $(wildcard common/*.hpp exact_bb/*.hpp geo_heuristic/*.hpp metaheuristic/*.hpp)
INSTANCE ?= instances/n15.json
ALGO ?= sa

drones: common/main.cpp $(HDR)
	$(CXX) $(CXXFLAGS) -o $@ common/main.cpp

run: drones
	@mkdir -p results
	./drones $(INSTANCE) --algo $(ALGO) --out results/solution.json

test: tests/tests.cpp $(HDR)
	$(CXX) $(CXXFLAGS) -o tests/run_tests tests/tests.cpp
	./tests/run_tests

instances:
	python3 scripts/generate.py

experiments: drones
	python3 scripts/experiments.py

plots:
	python3 scripts/plot.py

clean:
	rm -f drones tests/run_tests

.PHONY: run test instances experiments plots clean
