#ifndef AVL_BENCHMARK_H
#define AVL_BENCHMARK_H

#include <stdio.h>
#include "benchmark/benchmark.h"

void AVL_Sorted_Benchmark(FILE *csv, const BenchmarkInput *input);

void AVL_Inverted_Benchmark(FILE *csv, const BenchmarkInput *input);

void AVL_Random_Benchmark(FILE *csv, const BenchmarkInput *input);

#endif
