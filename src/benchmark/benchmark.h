#ifndef BENCHMARK_H
#define BENCHMARK_H

#include <stdio.h>
#include <time.h>

typedef struct BenchmarkInput {
    int n;
    int repetition;
    int *keys;
    int *searches;
    int *removal_order;
} BenchmarkInput;

typedef struct BenchmarkResult {
    double build_time;
    double search_time;
    int height;
    long long build_rotations;
    double removal_time;
    long long removal_rotations;
} BenchmarkResult;

double elapsed_seconds(struct timespec start, struct timespec end);

void write_row(FILE *csv, const BenchmarkInput *input, const BenchmarkResult *result);

void create_directory(const char *path);

FILE *open_csv(const char *path);

int *allocate_array(int n);

void fillArraySorted(int *array, int n);

void fillArrayInverted(int *array, int n);

void fillArrayRandom(int *array, int n);

void fillArraySearches(int *array, int n);

#endif
