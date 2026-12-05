#include <stdlib.h>
#include <time.h>
#include "avl/benchmark/avl-benchmark.h"
#include "avl/tree/avl-tree.h"

static void fail(const char *message, const char *scenario, const BenchmarkInput *input) {
    fprintf(stderr, "Error: %s (AVL, %s, n=%d, repetition %d)\n",
            message, scenario, input->n, input->repetition);
    exit(EXIT_FAILURE);
}

static BenchmarkResult avl_measure(const BenchmarkInput *input, const char *scenario) {
    BenchmarkResult result;
    struct timespec start;
    struct timespec end;
    AVLTree tree;
    int n = input->n;

    avl_init(&tree);

    // AVL Insert Benchmark
    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int i = 0; i < n; i++) {
        avl_insert(&tree, input->keys[i]);
    }
    clock_gettime(CLOCK_MONOTONIC, &end);

    result.build_time = elapsed_seconds(start, end);
    result.height = avl_get_height(&tree);
    result.build_rotations = avl_get_rotations(&tree);

    if (!avl_validate(&tree)) {
        fail("invalid tree after insertions", scenario, input);
    }

    int found = 0;

    // AVL Search Benchmark
    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int i = 0; i < n; i++) {
        found += avl_search(&tree, input->searches[i]);
    }
    clock_gettime(CLOCK_MONOTONIC, &end);

    result.search_time = elapsed_seconds(start, end);

    if (found != n) {
        fail("search did not find every existing key", scenario, input);
    }

    int half = n / 2;
    int removed = 0;

    // AVL Remove benchmark 1
    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int i = 0; i < half; i++) {
        removed += avl_remove(&tree, input->removal_order[i]);
    }
    clock_gettime(CLOCK_MONOTONIC, &end);

    result.removal_time = elapsed_seconds(start, end);

    // Validates the tree. If so, procceeds to remove the rest.
    if (!avl_validate(&tree)) {
        fail("invalid tree after removing half of the keys", scenario, input);
    }

    // AVL Remove benchmark 2
    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int i = half; i < n; i++) {
        removed += avl_remove(&tree, input->removal_order[i]);
    }
    clock_gettime(CLOCK_MONOTONIC, &end);

    result.removal_time += elapsed_seconds(start, end);
    result.removal_rotations = avl_get_rotations(&tree) - result.build_rotations;

    if (removed != n || tree.root != NULL || !avl_validate(&tree)) {
        fail("tree is not empty after removing every key", scenario, input);
    }

    avl_free(&tree);
    return result;
}

static void AVL_Benchmark(FILE *csv, const char *scenario, const BenchmarkInput *input) {
    BenchmarkResult result = avl_measure(input, scenario);
    write_row(csv, input, &result);
    printf("%d - AVL TREE: repetition %d done - %s\n", input->n, input->repetition, scenario);
}

void AVL_Sorted_Benchmark(FILE *csv, const BenchmarkInput *input) {
    AVL_Benchmark(csv, "SORTED", input);
}

void AVL_Inverted_Benchmark(FILE *csv, const BenchmarkInput *input) {
    AVL_Benchmark(csv, "INVERTED", input);
}

void AVL_Random_Benchmark(FILE *csv, const BenchmarkInput *input) {
    AVL_Benchmark(csv, "RANDOM", input);
}
