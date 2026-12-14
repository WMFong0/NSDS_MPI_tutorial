#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <mpi.h>

const int num_iter_per_proc = 10 * 1000 * 1000;

int **create_random_array(int num_elements, int max_value) {
  int **arr = (int **) malloc(sizeof(int) * num_elements * 2);
  for (int i=0; i<num_elements; i++) {
    srand(time(NULL));
    arr[i][0] = rand() % max_value;
    arr[i][1] = rand() % max_value;
  }
  return arr;
}

int main() {
  MPI_Init(NULL, NULL);
    
  int rank;
  int num_procs;
  int sum;
  
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &num_procs);

  srand(time(NULL) + rank);

  // TODO
  int local_inside = 0;

  for (int i = 0; i < num_iter_per_proc; i++) {
    double x = (double)rand() / RAND_MAX;
    double y = (double)rand() / RAND_MAX;

    if (x * x + y * y <= 1.0) {
      local_inside++;
    }
  }

  //int MPI_Reduce(const void* send_data, void* recv_data, int count, MPI_Datatype datatype, MPI_Op op, int root, MPI_Comm communicator);
  MPI_Reduce(&local_inside, &sum, 1, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD);
  
  if (rank == 0) {
    double pi = (4.0*sum) / (num_iter_per_proc*num_procs);
    printf("Pi = %f\n", pi);
  }
    
  MPI_Finalize();
  return 0;
}
// mpicc -o monte_carlo src/Lab1/monte_carlo.c
// mpirun -np 2 monte_carlo