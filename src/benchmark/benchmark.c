#include <errno.h>
#include <stdlib.h>
#include <sys/stat.h>
#include "benchmark/benchmark.h"

static const char *csv_header =
    "n,repeticao,tempo_construcao_s,tempo_busca_s,altura,rotacoes,tempo_remocao_s,rotacoes_remocao";

double elapsed_seconds(struct timespec start, struct timespec end) {
    return (double) (end.tv_sec - start.tv_sec) + 1e-9 * (double) (end.tv_nsec - start.tv_nsec);
}

void write_row(FILE *csv, const BenchmarkInput *input, const BenchmarkResult *result) {
    fprintf(csv, "%d,%d,%.9f,%.9f,%d,%lld,%.9f,%lld\n",
            input->n, input->repetition,
            result->build_time, result->search_time,
            result->height, result->build_rotations,
            result->removal_time, result->removal_rotations);
    fflush(csv);
}

void create_directory(const char *path) {
    if (mkdir(path, 0777) != 0 && errno != EEXIST) {
        fprintf(stderr, "Error: could not create directory %s\n", path);
        exit(EXIT_FAILURE);
    }
}

FILE *open_csv(const char *path) {
    FILE *csv = fopen(path, "w");

    fprintf(csv, "%s\n", csv_header);
    return csv;
}

int *allocate_array(int n) {
    int *array = malloc(sizeof(int) * n);

    return array;
}

void fillArraySorted(int *array, int n) {
    for (int i = 0; i < n; i++) {
        array[i] = i + 1;
    }
}

void fillArrayInverted(int *array, int n) {
    for (int i = 0; i < n; i++) {
        array[i] = n - i;
    }
}

void fillArrayRandom(int *array, int n) {
    fillArraySorted(array, n);

    for (int i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int temp = array[i];
        array[i] = array[j];
        array[j] = temp;
    }
}

void fillArraySearches(int *array, int n) {
    for (int i = 0; i < n; i++) {
        array[i] = rand() % n + 1;
    }
}
