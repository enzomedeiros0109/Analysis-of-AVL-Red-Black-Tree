#ifndef RB_BENCHMARK_H
#define RB_BENCHMARK_H

#include <stdio.h>
#include "benchmark/benchmark.h"

void RB_Sorted_Benchmark(FILE *csv, const BenchmarkInput *input);

void RB_Inverted_Benchmark(FILE *csv, const BenchmarkInput *input);

void RB_Random_Benchmark(FILE *csv, const BenchmarkInput *input);

#endif
