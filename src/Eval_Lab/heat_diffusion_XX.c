/*
 * Group number: 11
 * Group members: 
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
const int num_iterations = 1000;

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
static void generate_matrix(double *A) {
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            if (DEBUG) {
                val(A, r, c) = (r == N / 2 && c == N / 2) ? 1000.0 : 0.0;
            } else if (r == 0 || r == N - 1 || c == 0 || c == N - 1) {//Skipped border
                val(A, r, c) = 0.0;
            } else {
                val(A, r, c) = (double) (rand() % 100);
            }
        }
    }
}

// Prints the maximum value of the matrix at a given iteration and its position
// (index is the position in the linear array: row * N + column)
static void print_max(int iteration, double max, int index) {
    printf("Iteration: %d, max: %.6f, position: (%d, %d)\n", iteration, max, index / N, index % N);
}

int distribute_matrix(double *global_matrix, double *local_matrix, int rank){
    if (rank == 0){
        int last_matrix_ending_index = 0;

        for (int curr_rank = 0; curr_rank < size; curr_rank++){
            int local_matrix_start_index;
            int local_matrix_end_index;
            int new_size = N/size + 2;
            if(curr_rank == 0){
                local_matrix_start_index = (N / size) * curr_rank;
                new_size = N/size + 1;
            }
            else {local_matrix_start_index = (N / size) * curr_rank -1;}

            if (curr_rank == size -1){
                local_matrix_end_index = (N / size) * (curr_rank + 1) - 1;
                new_size = N/size + 1;
            }
            else {local_matrix_end_index = (N / size) * (curr_rank + 1);}

            double* curr_local_matrix = malloc( new_size * N * sizeof(double));
            last_matrix_ending_index = local_matrix_end_index;
            // Copy the matrix with border
            for(int row = 0; row < new_size; row++){
                for(int col = 0; col < N; col++){
                    curr_local_matrix[row * N + col] = val(full_matrix, local_matrix_start_index + row, col);
                }
            }

            printf("Successfully copied matrix for node %d\n", curr_rank);
            if (curr_rank == 0)
                local_matrix = curr_local_matrix;
            else {
                MPI_Send(curr_local_matrix, new_size * N, MPI_DOUBLE,
                        curr_rank, 0, MPI_COMM_WORLD);
                free(curr_local_matrix);
            }
            printf("Successfully send matrix for node %d\n", curr_rank);
        }
    }

    int new_size = N/size + 2;
    if(rank == 0 || rank == size -1){
        new_size = N/size + 1;
    }
    local_matrix = malloc(new_size * N * sizeof(double));
    MPI_Status status;
    MPI_Recv(local_matrix, new_size * N, MPI_DOUBLE, 0, 0, MPI_COMM_WORLD, &status);
    printf("Successfully recv matrix for node %d\n", curr_rank);
    return new_size;
}

double cal_avg(double * adj_val){
    double
}

// ---------------------------------------------------------------------------------------------

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (N % size != 0) {
        if (rank == 0) {
            fprintf(stderr, "N (%d) must be a multiple of the number of processes (%d)\n", N, size);
        }
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    // TODO: Process 0 allocates and initializes the matrix (use generate_matrix)
    double *full_matrix = NULL;
    double *local_matrix = NULL;
    if (rank == 0){
        full_matrix = malloc(N * N * sizeof(double));
        generate_matrix(full_matrix);
    }

    /*
    if (process == 0){
     1. Scatter the matrix
     2. Distribute the border row by 
     MPI_Scatter(full_matrix )
    }
     3. Process them
     4. Gather the full matrix
     5. Bcase the border row 
    */
    // TODO: Distribute the matrix to the processes
    int new_size = distribute_matrix(full_matrix, local_matrix, *rank);

    for (int it = 1; it <= num_iterations; it++) {
        // TODO: Implement one iteration of the simulation
        if (it != 1){
            distribute_matrix(full_matrix, local_matrix, *rank);
        }
        double *new_internal_matrix = malloc((new_size - 2) * N * sizeof(double));
        double max = 0.0;
        double max_pos[2] = {-1, -1};
        for(int row = 1; row < new_size; row++){
            val(new_internal_matrix, row, 0) = 0.0;
            val(new_internal_matrix, row, N-1) = 0.0;
            for(int col = 1; col < N - 1; col++){
                double new_val = cal_avg([
                    val(local_matrix,row-1,col),
                    val(local_matrix,row, col-1),
                    val(local_matrix,row, col+1),
                    val(local_matrix,row+1, col)
                ])
                val(new_internal_matrix, row, col) = new_val;
                if (new_val > max){
                    max = new_val;
                    max_pos[0] = row;
                    max_pos[1] = col;
                }
            }
        }
        // int MPI_Send(void* data, int count, MPI_Datatype datatype, int destination, int tag, MPI_Comm communicator);
        MPI_Send(new_internal_matrix, new_size * N, MPI_DOUBLE, 0, 0, MPI_COMM_WORLD);

        if (it % report_every == 0) {
            // TODO: Process 0 reports the maximum value and its position (use print_max)
        }
    }

    // TODO: Free the allocated memory
    if (rank == 0){
        free(full_matrix);
    }
    free(local_matrix);

    MPI_Finalize();
    return 0;
}

// mpicc -o heat_diffusion_XX src/Eval_Lab/heat_diffusion_XX.c
// mpirun -np 4 heat_diffusion_XX