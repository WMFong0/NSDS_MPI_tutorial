#include <mpi.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char** argv) {
  MPI_Init(NULL, NULL);

  int my_rank;
  MPI_Comm_rank(MPI_COMM_WORLD, &my_rank);
  
  /* For this one to work, there is 2 ways
    1. Retrive the size -> keep it inside the size
    2. Keep sending to +1, if 5 seconds no result, bring back to rank 0
  */

  // Solution 1
  int rs;
  int num_process;
  int iterations = 1;

  // Rank 0 initialize the sending process
  if (my_rank == 0){
    char Token[10] = "I_LOVE_C0";
    MPI_Send(Token, sizeof(Token), MPI_CHAR, 1, 0, MPI_COMM_WORLD);
  }
  while (1) {
    // Check who's next guy
    rs = MPI_Comm_size(MPI_COMM_WORLD, &num_process);
    if (rs != MPI_SUCCESS){
        printf("Failed to retrieve total size of process inside the ring. Exiting...");
        MPI_Finalize();
    }
    int rank_to_send = (my_rank + 1) % num_process;
    int rank_to_recv = (my_rank == 0)? num_process-1: my_rank - 1;

    // Grab token
    char Token_to_recv[10];
    MPI_Status status;
    MPI_Recv(Token_to_recv, sizeof(Token_to_recv), MPI_CHAR, rank_to_recv, 0, MPI_COMM_WORLD, &status);
    
    // Print token
    printf("Received Token at rank %d: %s\n", my_rank, Token_to_recv);
    Token_to_recv[8] = (iterations + '0');
    if (iterations == 10){
      printf("Reaching 10th iterations. Exiting...\n");
      MPI_Finalize();
      break;
    }
    iterations++;

    // Pass the token to the next person
    MPI_Send(Token_to_recv, sizeof(Token_to_recv), MPI_UNSIGNED_CHAR, rank_to_send, 0, MPI_COMM_WORLD);
  }
  MPI_Finalize();
}

