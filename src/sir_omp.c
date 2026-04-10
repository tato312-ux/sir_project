#include <errno.h>
#include <limits.h>
#include <math.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define S 0
#define I 1
#define R 2

static double next_random(unsigned int *state) {
    *state ^= *state << 13;
    *state ^= *state >> 17;
    *state ^= *state << 5;
    return (double)(*state) / (double)UINT_MAX;
}

static void print_usage(const char *program_name) {
    fprintf(stderr,
            "Uso: %s <N> <steps> <beta> <gamma> <threads>\n"
            "  N: tamano de la malla (entero > 0)\n"
            "  steps: iteraciones (entero > 0)\n"
            "  beta: probabilidad de contagio [0, 1]\n"
            "  gamma: probabilidad de recuperacion [0, 1]\n"
            "  threads: cantidad de hilos OpenMP (entero > 0)\n",
            program_name);
}

static int parse_int_arg(const char *text, const char *name, int min_value) {
    char *end_ptr = NULL;
    long value = 0;

    errno = 0;
    value = strtol(text, &end_ptr, 10);
    if (errno != 0 || end_ptr == text || *end_ptr != '\0' || value < min_value) {
        fprintf(stderr, "Valor invalido para %s: %s\n", name, text);
        exit(EXIT_FAILURE);
    }

    return (int)value;
}

static double parse_probability_arg(const char *text, const char *name) {
    char *end_ptr = NULL;
    double value = 0.0;

    errno = 0;
    value = strtod(text, &end_ptr);
    if (errno != 0 || end_ptr == text || *end_ptr != '\0' || value < 0.0 || value > 1.0) {
        fprintf(stderr, "Valor invalido para %s: %s\n", name, text);
        exit(EXIT_FAILURE);
    }

    return value;
}

int main(int argc, char *argv[]) {
    if (argc != 6) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    const int N = parse_int_arg(argv[1], "N", 1);
    const int steps = parse_int_arg(argv[2], "steps", 1);
    const double beta = parse_probability_arg(argv[3], "beta");
    const double gamma = parse_probability_arg(argv[4], "gamma");
    const int threads = parse_int_arg(argv[5], "threads", 1);
    const size_t total = (size_t)N * (size_t)N;

    int *grid = malloc(total * sizeof(int));
    int *next = malloc(total * sizeof(int));
    if (grid == NULL || next == NULL) {
        fprintf(stderr, "No se pudo reservar memoria para una malla de %d x %d.\n", N, N);
        free(grid);
        free(next);
        return EXIT_FAILURE;
    }

    omp_set_num_threads(threads);

    for (size_t idx = 0; idx < total; idx++) {
        grid[idx] = S;
    }

    grid[(N / 2) * N + (N / 2)] = I;

    for (int step = 0; step < steps; step++) {
        memcpy(next, grid, total * sizeof(int));

        int S_count = 0;
        int I_count = 0;
        int R_count = 0;

        #pragma omp parallel
        {
            unsigned int seed = (unsigned int)time(NULL) ^
                                (unsigned int)(step * 2654435761u) ^
                                (unsigned int)(omp_get_thread_num() * 2246822519u);

            if (seed == 0u) {
                seed = 1u;
            }

            #pragma omp for reduction(+:S_count, I_count, R_count)
            for (int i = 0; i < N; i++) {
                for (int j = 0; j < N; j++) {
                    const int idx = i * N + j;

                    if (grid[idx] == S) {
                        int infected_neighbors = 0;

                        if (i > 0 && grid[(i - 1) * N + j] == I) infected_neighbors++;
                        if (i < N - 1 && grid[(i + 1) * N + j] == I) infected_neighbors++;
                        if (j > 0 && grid[i * N + (j - 1)] == I) infected_neighbors++;
                        if (j < N - 1 && grid[i * N + (j + 1)] == I) infected_neighbors++;

                        if (infected_neighbors > 0) {
                            const double infection_prob =
                                1.0 - pow(1.0 - beta, infected_neighbors);
                            const double random_value = next_random(&seed);

                            if (random_value < infection_prob) {
                                next[idx] = I;
                            }
                        }
                    } else if (grid[idx] == I) {
                        const double random_value = next_random(&seed);
                        if (random_value < gamma) {
                            next[idx] = R;
                        }
                    }

                    if (next[idx] == S) S_count++;
                    if (next[idx] == I) I_count++;
                    if (next[idx] == R) R_count++;
                }
            }
        }

        memcpy(grid, next, total * sizeof(int));
        printf("%d %d %d\n", S_count, I_count, R_count);
    }

    free(grid);
    free(next);
    return EXIT_SUCCESS;
}
