#include <stdio.h>
#include <stdlib.h>
#include <omp.h>
#include <time.h>

#define S 0
#define I 1
#define R 2

int main(int argc, char *argv[]) {
    int N = atoi(argv[1]);
    int steps = atoi(argv[2]);
    double beta = atof(argv[3]);
    double gamma = atof(argv[4]);
    int threads = atoi(argv[5]);

    omp_set_num_threads(threads);

    int total = N * N;

    int **grid = malloc(N * sizeof(int *));
    int **next = malloc(N * sizeof(int *));
    for (int i = 0; i < N; i++) {
        grid[i] = malloc(N * sizeof(int));
        next[i] = malloc(N * sizeof(int));
    }

    srand(time(NULL));

    // Inicializar todo como susceptible
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            grid[i][j] = S;

    // Infectado inicial
    grid[N/2][N/2] = I;

    for (int step = 0; step < steps; step++) {

        // Copiar estados
        for (int i = 0; i < N; i++)
            for (int j = 0; j < N; j++)
                next[i][j] = grid[i][j];

        int S_count = 0, I_count = 0, R_count = 0;

        #pragma omp parallel for reduction(+:S_count,I_count,R_count)
        for (int i = 0; i < N; i++) {
            for (int j = 0; j < N; j++) {

                if (grid[i][j] == S) {
                    int infected_neighbors = 0;

                    // 4 vecinos
                    if (i > 0 && grid[i-1][j] == I) infected_neighbors++;
                    if (i < N-1 && grid[i+1][j] == I) infected_neighbors++;
                    if (j > 0 && grid[i][j-1] == I) infected_neighbors++;
                    if (j < N-1 && grid[i][j+1] == I) infected_neighbors++;

                    double prob = 1 - (1 - beta) * infected_neighbors;
                    double r = rand() / (double) RAND_MAX;

                    if (r < prob)
                        next[i][j] = I;

                } else if (grid[i][j] == I) {
                    double r = rand() / (double) RAND_MAX;
                    if (r < gamma)
                        next[i][j] = R;
                }

                // conteo
                if (next[i][j] == S) S_count++;
                if (next[i][j] == I) I_count++;
                if (next[i][j] == R) R_count++;
            }
        }

        // copiar next → grid
        for (int i = 0; i < N; i++)
            for (int j = 0; j < N; j++)
                grid[i][j] = next[i][j];

        printf("%d %d %d\n", S_count, I_count, R_count);
    }

    return 0;
}








