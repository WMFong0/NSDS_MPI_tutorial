#include <mpi.h>
#include <stdio.h>

int main(int argc, char** argv) {
  MPI_Init(NULL, NULL);

  int my_rank;
  MPI_Comm_rank(MPI_COMM_WORLD, &my_rank);
  int other_rank = 1 - my_rank; 

  int curr = 0;
  if (my_rank == 0){
    // Trigger the initialization:
    printf("Sending number from rank %d to rank %d: %d\n", my_rank, other_rank, curr);
    MPI_Send(&curr, 1, MPI_INT, other_rank, 0, MPI_COMM_WORLD);
  }
  // Wait for Send and recursive add
  while (curr + 1 < 100) {
    MPI_Status recv_status;
    MPI_Recv(&curr, 1, MPI_INT, other_rank, 0, MPI_COMM_WORLD, &recv_status);
    printf("Receive number from rank %d to rank %d: %d\n", recv_status.MPI_SOURCE, my_rank, curr);
    curr++;
    printf("Sending number from rank %d to rank %d: %d\n", my_rank, other_rank, curr);
    MPI_Send(&curr, 1, MPI_INT, other_rank, 0, MPI_COMM_WORLD);
  }


  MPI_Finalize();
}

