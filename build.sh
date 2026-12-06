#!/usr/bin/env bash
# Builds everything, runs the unit tests, generates test data and runs the benchmark.
# Usage (from the repo root, in Git Bash / Linux / macOS):  bash build.sh
set -e
FLAGS="-std=c++17 -O2"

echo "== Building"
g++ $FLAGS src/main.cpp        -o trainhop
g++ $FLAGS tools/gen.cpp       -o gen
g++ $FLAGS bench/bench.cpp     -o bench_run
g++ $FLAGS tests/test_mock.cpp -o test_run

echo "== Unit tests"
./test_run

echo "== Generating synthetic network"
mkdir -p data/synthetic
./gen data/synthetic 400 25 42

echo "== Differential tests + benchmark"
./bench_run data/synthetic 1000
