#include <stdlib.h>
#include <time.h>
#include "red-black/benchmark/rb-benchmark.h"
#include "red-black/tree/red-black-tree.h"

static void fail(const char *message, const char *scenario, const BenchmarkInput *input) {
    fprintf(stderr, "Error: %s (RB, %s, n=%d, repetition %d)\n",
            message, scenario, input->n, input->repetition);
    exit(EXIT_FAILURE);
}

static BenchmarkResult rb_measure(const BenchmarkInput *input, const char *scenario) {
    BenchmarkResult result;
    struct timespec start;
    struct timespec end;
    RBTree tree;
    int n = input->n;

    rb_init(&tree);

    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int i = 0; i < n; i++) {
        rb_insert(&tree, input->keys[i]);
    }
    clock_gettime(CLOCK_MONOTONIC, &end);

    result.build_time = elapsed_seconds(start, end);
    result.height = rb_get_height(&tree);
    result.build_rotations = rb_get_rotations(&tree);

    if (!rb_validate(&tree)) {
        fail("invalid tree after insertions", scenario, input);
    }

    int found = 0;

    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int i = 0; i < n; i++) {
        found += rb_search(&tree, input->searches[i]);
    }
    clock_gettime(CLOCK_MONOTONIC, &end);

    result.search_time = elapsed_seconds(start, end);

    if (found != n) {
        fail("search did not find every existing key", scenario, input);
    }

    int half = n / 2;
    int removed = 0;

    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int i = 0; i < half; i++) {
        removed += rb_remove(&tree, input->removal_order[i]);
    }
    clock_gettime(CLOCK_MONOTONIC, &end);

    result.removal_time = elapsed_seconds(start, end);

    if (!rb_validate(&tree)) {
        fail("invalid tree after removing half of the keys", scenario, input);
    }

    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int i = half; i < n; i++) {
        removed += rb_remove(&tree, input->removal_order[i]);
    }
    clock_gettime(CLOCK_MONOTONIC, &end);

    result.removal_time += elapsed_seconds(start, end);
    result.removal_rotations = rb_get_rotations(&tree) - result.build_rotations;

    if (removed != n || tree.root != tree.nil || !rb_validate(&tree)) {
        fail("tree is not empty after removing every key", scenario, input);
    }

    rb_free(&tree);
    return result;
}

static void RB_Benchmark(FILE *csv, const char *scenario, const BenchmarkInput *input) {
    BenchmarkResult result = rb_measure(input, scenario);
    write_row(csv, input, &result);
    printf("%d - RB TREE: repetition %d done - %s\n", input->n, input->repetition, scenario);
}

void RB_Sorted_Benchmark(FILE *csv, const BenchmarkInput *input) {
    RB_Benchmark(csv, "SORTED", input);
}

void RB_Inverted_Benchmark(FILE *csv, const BenchmarkInput *input) {
    RB_Benchmark(csv, "INVERTED", input);
}

void RB_Random_Benchmark(FILE *csv, const BenchmarkInput *input) {
    RB_Benchmark(csv, "RANDOM", input);
}
