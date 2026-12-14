#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <mpi.h>

// Creates an array of random numbers.
int *create_random_array(int num_elements, int max_value) {
  int *arr = (int *) malloc(sizeof(int)*num_elements);
  for (int i=0; i<num_elements; i++) {
    arr[i] = (rand() % max_value);
  }
  return arr;
}

// Process 0 selects a number num.
// All other processes have an array that they filter to only keep the elements
// that are multiples of num.
// Process 0 collects the filtered arrays and print them.
int main(int argc, char** argv) {
  // Maximum value for each element in the arrays
  const int max_val = 100;
  // Number of elements for each processor
  int num_elements_per_proc = 50;
  // Number to filter by
  int num_to_filter_by = 2;
  if (argc > 1) {
    num_elements_per_proc = atoi(argv[1]);
  }

  // Init random number generator
  srand(time(NULL));

  MPI_Init(NULL, NULL);

  int my_rank, world_size; 
  MPI_Comm_rank(MPI_COMM_WORLD, &my_rank);
  MPI_Comm_size(MPI_COMM_WORLD, &world_size);

  // Process 0 selects the num
  int num;
  if (my_rank == 0) {
    num = num_to_filter_by;
  }

  // TODO
  /*
  – Process P0 broadcasts a number N
  – Each process creates a random array of numbers
  – Each process filters the input list by retaining only
  numbers that are multiples of N
  – Process P0 receives the results from all other
  processes, stores them in an array, and prints them
  */

  if (my_rank == 0){
    printf("The number to be filtered is %d\n", num);
  }
  // Root: Tell everyone the num to be filter by; Receiver: Replace num to the number of board
  MPI_Bcast(&num, 1, MPI_INT, 0, MPI_COMM_WORLD);

  // Generate array
  int *numbers = (int *)create_random_array(num_elements_per_proc, max_val);

  // Print list
  printf("The original list at node %d: [", my_rank);
  for(int i = 0; i < num_elements_per_proc; i++){
    printf(((i < num_elements_per_proc - 1)?"%d,": "%d]\n"), numbers[i]);
  }

  // Filter out the array
  int new_size = 0;
  for (int i = 0; i < num_elements_per_proc; i++) {
    if (numbers[i] % num == 0) {
        numbers[new_size] = numbers[i];
        (new_size)++;
    }
  }

  // Drop the duplicated values
  for(int i = new_size; i < num_elements_per_proc; i++){
    numbers[i] = 0;
  }

  // Print list
  printf("The filtered list at node %d: [", my_rank);
  for(int i = 0; i < new_size; i++){
    printf(((i < new_size - 1)?"%d,": "%d]\n"), numbers[i]);
  }

  int *numbers_to_be_recv = (int *) malloc(num_elements_per_proc * world_size * sizeof(int));
  MPI_Gather(numbers, num_elements_per_proc, MPI_INT, numbers_to_be_recv, num_elements_per_proc, MPI_INT, 0, MPI_COMM_WORLD);
  
  if (my_rank == 0){

    // Drop 0
    new_size = 0;
    for(int i = 0; i < world_size; i++){
      for(int j = 0; j < num_elements_per_proc; j++){
        int index = i * num_elements_per_proc + j;
        if (numbers_to_be_recv[index] == 0) {
          break;
        }
        numbers_to_be_recv[new_size] = numbers_to_be_recv[index];
        new_size++;
      }
    }

    // Print list
    printf("The final filtered list: [");
    for(int i = 0; i < new_size; i++){
      printf(((i < new_size - 1)?"%d,": "%d]\n"), numbers_to_be_recv[i]);
    }
  }

  MPI_Barrier(MPI_COMM_WORLD);
  MPI_Finalize();
}