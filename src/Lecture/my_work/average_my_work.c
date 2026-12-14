#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <mpi.h>

// Creates an array of random numbers
int *create_random_array(int num_elements, int max_value) {
  int *arr = (int *) malloc(sizeof(int)*num_elements);
  for (int i=0; i<num_elements; i++) {
    arr[i] = (rand() % max_value);
  }
  return arr;
}

// Computes the average value
float compute_average(int *array, int num_elements) {
  int sum = 0;
  for (int i=0; i<num_elements; i++) {
    sum += array[i];
  }
  return ((float) sum) / num_elements;
}

// Computes final average value
float compute_final_average(float *array, int num_elements) {
  float sum = 0.0f;
  for (int i=0; i<num_elements; i++) {
    sum += array[i];
  }
  return  sum/num_elements;
}

int main(int argc, char** argv) {
  // Number of elements for each processor
  int num_elements_per_proc = 1000;
  if (argc > 1) {
    num_elements_per_proc = atoi(argv[1]);
  }

  // Init random number generator
  srand(time(NULL));

  MPI_Init(NULL, NULL);

  int my_rank, world_size; 
  MPI_Comm_rank(MPI_COMM_WORLD, &my_rank);
  MPI_Comm_size(MPI_COMM_WORLD, &world_size);

  // Process 0 creates the array
  int *global_arr = NULL;
  if (my_rank == 0) {
    global_arr = create_random_array(num_elements_per_proc * world_size, 100);
  }

  // TODO
  int *data_to_be_recv = malloc(num_elements_per_proc * sizeof(int)); // Everyone receives
  MPI_Scatter(global_arr, num_elements_per_proc, MPI_INT, data_to_be_recv, num_elements_per_proc, MPI_INT, 0, MPI_COMM_WORLD);
  free(global_arr);

  // print received data
  printf("Receive data at node %d, data: [", my_rank);
  for (int i = 0; i < num_elements_per_proc; i++){
    printf((i < num_elements_per_proc - 1)?"%d, ": "%d]\n", data_to_be_recv[i]);
  }

  // Calculate Average at each node
  float average = compute_average(data_to_be_recv, num_elements_per_proc);
  free(data_to_be_recv);
  printf("The Avg at node %d is %f\n", my_rank, average);

  // Retrieve Average from everyone
  float* average_to_recv = NULL;
  if (my_rank == 0){
    average_to_recv = malloc(world_size * sizeof(float));
  }
  MPI_Gather(&average, 1, MPI_FLOAT, average_to_recv, 1, MPI_FLOAT, 0, MPI_COMM_WORLD);

  // Calculate Final Average
  if(my_rank == 0){
    // Print received average
    printf("Receive average, data: [");
    for (int i = 0; i < world_size; i++){
      printf((i < world_size - 1)?"%f, ": "%f]\n", average_to_recv[i]);
    }

    // Calculate average
    float final_average = compute_final_average(average_to_recv, world_size);
    free(average_to_recv);

    printf("The Final Average is %f", final_average);
  }

  MPI_Barrier(MPI_COMM_WORLD);
  MPI_Finalize();
}

// mpicc -o average_my_work src/Lecture/average_my_work.c
// mpirun -np 2 average_my_work