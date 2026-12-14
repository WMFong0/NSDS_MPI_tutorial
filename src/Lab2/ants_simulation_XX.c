#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <mpi.h>
#include <math.h>

/*
 * Group number: XX
 *
 * Group members
 *  - Student 1
 *  - Student 2
 *  - Student 3
 */

const float min = 0;
const float max = 1000;
const float len = max - min;
const int num_ants = 8 * 1000 * 1000;
const int num_food_sources = 10;
const int num_iterations = 500;

float random_position() {
  return min + (float) (((double) rand() / RAND_MAX) * (max - min));
}

/*
 * Process 0 invokes this function to initialize food sources.
 */
void init_food_sources(float* food_sources) {
  for (int i=0; i<num_food_sources; i++) {
    food_sources[i] = random_position();
  }
}

/*
 * Process 0 invokes this function to initialize the position of ants.
 */
void init_ants(float* ants) {
  for (int i=0; i<num_ants; i++) {
    ants[i] = random_position();
  }
}

// Computer Center of ants pos
void compute_ants_center(float* ants, double* center){
  float sum_ants_pos = 0;
  for (int ant_index = 0; ant_index < num_ants; ant_index++){
    sum_ants_pos += ants[ant_index];
  }
  *center = sum_ants_pos / num_ants;
}

int main() {
  MPI_Init(NULL, NULL);
    
  int rank;
  int num_procs;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &num_procs);

  if (num_ants % num_procs != 0) {
    if (rank == 0) printf("The number of ants must be a multiple of the number of processes.\n");
    MPI_Finalize();
    return 0;
  }
  
  srand(rank);

  // Allocate space in each process for food sources and ants
  // TODO
  int local_num_ants = num_ants / num_procs;
  float *food_sources = calloc(num_food_sources, sizeof(float));
  float *local_ants = malloc(local_num_ants * sizeof(float));
  float *all_ants = NULL;
  
  if (rank == 0){
  // Process 0 initializes food sources and ants
  // TODO
    init_food_sources(food_sources);
    all_ants = malloc(num_ants * sizeof(float));
    init_ants(all_ants);
  }
  // Process 0 distributes food sources and ants
  // TODO
  // int MPI_Bcast(void* data, int count, MPI_Datatype datatype, int root, MPI_Comm communicator);
  MPI_Bcast(food_sources, num_food_sources, MPI_FLOAT, 0, MPI_COMM_WORLD);
  // Scattered ants data for calculation
  // int MPI_Scatter(const void* send_data, int send_count, MPI_Datatype send_datatype, void* recv_data, int recv_count, MPI_Datatype recv_datatype, int root, MPI_Comm communicator);
  MPI_Scatter(all_ants, local_num_ants, MPI_FLOAT, local_ants, local_num_ants, MPI_FLOAT, 0, MPI_COMM_WORLD);

  // Iterative simulation
  double center = 0; // TODO
  if (rank == 0){
    compute_ants_center(all_ants, &center);
  }
  // int MPI_Bcast(void* data, int count, MPI_Datatype datatype, int root, MPI_Comm communicator);
  MPI_Bcast(&center, 1, MPI_DOUBLE, 0, MPI_COMM_WORLD);

  for (int iter=0; iter<num_iterations; iter++) {
    // TODO

    /*
    1. Scattered ants data for calculation
    2. Each Processer process the ants data that belongs to them
    3. Bring back all ants data at once for calculation
    */
    
    // Compute the latest ants pos
    float local_sum = 0;
    for (int ant_index = 0; ant_index < local_num_ants; ant_index++){
      float curr_ants_loc = local_ants[ant_index];

      // Compute the closet food source
      int closest_food_source_index = 0;
      float min_food_source_dist = fabsf(food_sources[closest_food_source_index] - curr_ants_loc);

      for(int food_source_index = 1; food_source_index < num_food_sources; food_source_index++){
        float curr_food_source = food_sources[food_source_index];
        float curr_food_source_dist = fabsf(curr_food_source - curr_ants_loc);
        if (curr_food_source_dist < min_food_source_dist){
          closest_food_source_index = food_source_index;
          min_food_source_dist = curr_food_source_dist;
        }
      }
      
      float F1_strength = 0.01*(food_sources[closest_food_source_index] - curr_ants_loc);
      float F2_strength = 0.012*(center - curr_ants_loc);
      
      float final_ant_pos = curr_ants_loc + F1_strength + F2_strength;
      local_ants[ant_index] = final_ant_pos;
      local_sum += final_ant_pos;
    }
    float global_sum = 0;
    //int MPI_Allreduce(const void* send_data, void* recv_data, int count, MPI_Datatype datatype, MPI_Op op, MPI_Comm communicator);
    MPI_Allreduce(&local_sum, &global_sum, 1, MPI_FLOAT, MPI_SUM, MPI_COMM_WORLD);
    
    center = global_sum / num_ants;
    if (rank == 0) {
      printf("Iteration: %d - Average position: %f\n", iter, center);
    }
    MPI_Bcast(&center, 1, MPI_DOUBLE, 0, MPI_COMM_WORLD);
  }

  // Free memory
  // TODO
  free(food_sources);
  free(local_ants);
  if(rank == 0){
    free(all_ants);
  }

  MPI_Finalize();
  return 0;
}

// mpicc -o ants_simulation_XX src/Lab2/ants_simulation_XX.c
// mpirun -np 2 ants_simulation_XX