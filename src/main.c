#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "benchmark/benchmark.h"
#include "avl/benchmark/avl-benchmark.h"

#define REPETITIONS 50
#define INPUT_COUNT 10

static const int inputs[INPUT_COUNT] = {
    1000, 2000, 5000, 10000, 20000,
    50000, 100000, 200000, 500000, 1000000
};

int main(void) {
    srand((unsigned int) time(NULL));

    create_directory("data");
    create_directory("data/avl");

    FILE *avlSorted = open_csv("data/avl/avl_crescente.csv");
    FILE *avlInverted = open_csv("data/avl/avl_decrescente.csv");
    FILE *avlRandom = open_csv("data/avl/avl_aleatorio.csv");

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

            AVL_Sorted_Benchmark(avlSorted, &input);
        }
        printf("AVL Tree validated for scenario SORTED, input %d (methods: insert, remove)\n", n);

        for (int repetition = 1; repetition <= REPETITIONS; repetition++) {
            input.repetition = repetition;
            fillArrayInverted(input.keys, n);
            fillArraySearches(input.searches, n);
            fillArrayRandom(input.removal_order, n);

            AVL_Inverted_Benchmark(avlInverted, &input);
        }
        printf("AVL Tree validated for scenario INVERTED, input %d (methods: insert, remove)\n", n);

        for (int repetition = 1; repetition <= REPETITIONS; repetition++) {
            input.repetition = repetition;
            fillArrayRandom(input.keys, n);
            fillArraySearches(input.searches, n);
            fillArrayRandom(input.removal_order, n);

            AVL_Random_Benchmark(avlRandom, &input);
        }
        printf("AVL Tree validated for scenario RANDOM, input %d (methods: insert, remove)\n", n);

        free(input.keys);
        free(input.searches);
        free(input.removal_order);
    }

    fclose(avlSorted);
    fclose(avlInverted);
    fclose(avlRandom);

    return EXIT_SUCCESS;
}
