/*
 * Group number: 11
 * Group members: Simone De Carlo, Fong Wai Ming, Osama Atiqi
 */

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>

// Set DEBUG to 1 to obtain a deterministic matrix and check the correctness of your code
#define DEBUG 0

// Size of the matrix (N x N). It must be a multiple of the number of processes
const int N = 256;

// Number of iterations of the simulation
const int num_iterations = 100;

// The maximum value is reported every report_every iterations
const int report_every = 10;

// Access the value of matrix A (stored in a linear array, row-major format) in row r and column c.
// It works on any array with rows of N elements (also on a portion of the matrix)
#define val(A, r, c) ((A)[(r) * N + (c)])

// ---------------------------------------------------------------------------------------------
// PROVIDED: do not modify
// ---------------------------------------------------------------------------------------------

// Initializes the N x N matrix A: global borders are 0, other values are pseudo-random in [0, 100)
// With DEBUG = 1 all values are 0, except for a single point in the middle of the matrix (1000)
static void generate_matrix(double *A)
{
    for (int r = 0; r < N; r++)
    {
        for (int c = 0; c < N; c++)
        {
            if (DEBUG)
            {
                val(A, r, c) = (r == N / 2 && c == N / 2) ? 1000.0 : 0.0;
            }
            else if (r == 0 || r == N - 1 || c == 0 || c == N - 1)
            {
                val(A, r, c) = 0.0;
            }
            else
            {
                val(A, r, c) = (double)(rand() % 100);
            }
        }
    }
}

// Prints the maximum value of the matrix at a given iteration and its position
// (index is the position in the linear array: row * N + column)
static void print_max(int iteration, double max, int index)
{
    printf("Iteration: %d, max: %.6f, position: (%d, %d)\n", iteration, max, index / N, index % N);
}

// ---------------------------------------------------------------------------------------------

int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (N % size != 0)
    {
        if (rank == 0)
        {
            fprintf(stderr, "N (%d) must be a multiple of the number of processes (%d)\n", N, size);
        }
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    // TODO: Process 0 allocates and initializes the matrix (use generate_matrix)
    double *A = NULL;
    if (rank == 0)
    {
        A = malloc(N * N * sizeof(double));
        generate_matrix(A);
    }

    int local_rows = N / size;
    int local_count = local_rows * N;
    // row 0 and local_rows+1 are used to handle rows out of the prcessor "scope"
    double *current = malloc((local_rows + 2) * N * sizeof(*current));
    double *next = malloc((local_rows + 2) * N * sizeof(*next));

    // TODO: Distribute the matrix to the processes
    MPI_Scatter(A, local_count, MPI_DOUBLE,
                &val(current, 1, 0), local_count, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    free(A);

    // handles the first and last rank since we do not have a previous and next respectively
    int first_row = rank == 0 ? 2 : 1;
    int last_row = rank == size - 1 ? local_rows - 1 : local_rows;
    int above = rank == 0 ? MPI_PROC_NULL : rank - 1;
    int below = rank == size - 1 ? MPI_PROC_NULL : rank + 1;

    // to handle maximum values
    double *max = NULL;

    for (int it = 1; it <= num_iterations; it++)
    {
        // TODO: Implement one iteration of the simulation
        MPI_Sendrecv(&val(current, 1, 0), N, MPI_DOUBLE, above, 0,
                     &val(current, local_rows + 1, 0), N, MPI_DOUBLE, below, 0,
                     MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        MPI_Sendrecv(&val(current, local_rows, 0), N, MPI_DOUBLE, below, 1,
                     &val(current, 0, 0), N, MPI_DOUBLE, above, 1,
                     MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        for (int r = first_row; r <= last_row; r++)
        {
            for (int c = 1; c < N - 1; c++)
            {
                val(next, r, c) = (val(current, r - 1, c) +
                                   val(current, r + 1, c) +
                                   val(current, r, c - 1) +
                                   val(current, r, c + 1)) /
                                  4.0;
            }
        }
        double *previous = current;
        current = next;
        next = previous;

        if (rank == 0)
            max = calloc((size_t)(size * 2), sizeof(double));
        if (it % report_every == 0)
        {
            // TODO: Process 0 reports the maximum value and its position (use print_max)
            double *owned = &val(current, 1, 0);
            int local_index = 0;
            for (int i = 1; i < local_count; i++)
            {
                if (owned[i] > owned[local_index])
                {
                    local_index = i;
                }
            }

            // (local_max, global_index_of_local_max)
            double local_max[2] = {owned[local_index], rank * local_count + local_index};
            MPI_Gather(local_max, 2, MPI_DOUBLE, max, 2, MPI_DOUBLE, 0, MPI_COMM_WORLD);
            if (rank == 0)
            {
                int best = 0;
                for (int p = 1; p < size; p++)
                {
                    if (max[2 * p] > max[2 * best])
                    {
                        best = p;
                    }
                }
                print_max(it, max[2 * best], (int)max[2 * best + 1]);
            }
        }
    }

    // TODO: Free the allocated memory
    free(next);
    free(current);

    free(max);

    MPI_Finalize();
    return 0;
}

// mpicc -o heat_diffusion_11 src/Eval_Lab/heat_diffusion_11.c
// mpirun -np 4 heat_diffusion_11