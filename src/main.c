#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "benchmark/benchmark.h"
#include "avl/benchmark/avl-benchmark.h"
#include "red-black/benchmark/rb-benchmark.h"

#define REPETITIONS 50
#define INPUT_COUNT 10

static const int inputs[INPUT_COUNT] = {
    1000, 2000, 5000, 10000, 20000,
    50000, 100000, 200000, 500000, 1000000
};

static void print_validated(bool run_avl, bool run_rb, const char *scenario, int n) {
    if (run_avl) {
        printf("AVL Tree validated for scenario %s, input %d (methods: insert, remove)\n", scenario, n);
    }

    if (run_rb) {
        printf("Red-Black Tree validated for scenario %s, input %d (methods: insert, remove)\n", scenario, n);
    }
}

int main(int argc, char *argv[]) {
    bool run_avl = true;
    bool run_rb = true;

    if (argc > 1 && strcmp(argv[1], "avl") == 0) {
        run_rb = false;
    } else if (argc > 1 && strcmp(argv[1], "rbt") == 0) {
        run_avl = false;
    } else if (argc > 1) {
        fprintf(stderr, "Usage: %s [avl|rbt]\n", argv[0]);
        return EXIT_FAILURE;
    }

    srand((unsigned int) time(NULL));

    create_directory("data");

    FILE *avlSorted = NULL;
    FILE *avlInverted = NULL;
    FILE *avlRandom = NULL;

    if (run_avl) {
        create_directory("data/avl");
        avlSorted = open_csv("data/avl/avl_crescente.csv");
        avlInverted = open_csv("data/avl/avl_decrescente.csv");
        avlRandom = open_csv("data/avl/avl_aleatorio.csv");
    }

    FILE *rbSorted = NULL;
    FILE *rbInverted = NULL;
    FILE *rbRandom = NULL;

    if (run_rb) {
        create_directory("data/red-black");
        rbSorted = open_csv("data/red-black/rb_crescente.csv");
        rbInverted = open_csv("data/red-black/rb_decrescente.csv");
        rbRandom = open_csv("data/red-black/rb_aleatorio.csv");
    }

    for (int i = 0; i < INPUT_COUNT; i++) {
        int n = inputs[i];

        BenchmarkInput input;
        input.n = n;
        input.keys = allocate_array(n);
        input.searches = allocate_array(n);
        input.removal_order = allocate_array(n);

        for (int repetition = 1; repetition <= REPETITIONS; repetition++) {
            input.repetition = repetition;
            fillArraySorted(input.keys, n);
            fillArraySearches(input.searches, n);
            fillArrayRandom(input.removal_order, n);

            if (run_avl) {
                AVL_Sorted_Benchmark(avlSorted, &input);
            }
            if (run_rb) {
                RB_Sorted_Benchmark(rbSorted, &input);
            }
        }
        print_validated(run_avl, run_rb, "SORTED", n);

        for (int repetition = 1; repetition <= REPETITIONS; repetition++) {
            input.repetition = repetition;
            fillArrayInverted(input.keys, n);
            fillArraySearches(input.searches, n);
            fillArrayRandom(input.removal_order, n);

            if (run_avl) {
                AVL_Inverted_Benchmark(avlInverted, &input);
            }
            if (run_rb) {
                RB_Inverted_Benchmark(rbInverted, &input);
            }
        }
        print_validated(run_avl, run_rb, "INVERTED", n);

        for (int repetition = 1; repetition <= REPETITIONS; repetition++) {
            input.repetition = repetition;
            fillArrayRandom(input.keys, n);
            fillArraySearches(input.searches, n);
            fillArrayRandom(input.removal_order, n);

            if (run_avl) {
                AVL_Random_Benchmark(avlRandom, &input);
            }
            if (run_rb) {
                RB_Random_Benchmark(rbRandom, &input);
            }
        }
        print_validated(run_avl, run_rb, "RANDOM", n);

        free(input.keys);
        free(input.searches);
        free(input.removal_order);
    }

    if (run_avl) {
        fclose(avlSorted);
        fclose(avlInverted);
        fclose(avlRandom);
    }

    if (run_rb) {
        fclose(rbSorted);
        fclose(rbInverted);
        fclose(rbRandom);
    }

    return EXIT_SUCCESS;
}
