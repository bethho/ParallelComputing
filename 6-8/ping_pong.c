#include "mpi.h"
#include <stdio.h>
#include <stdlib.h>

int main (int argc, char *argv[]) 
{
    int round = 1000;
    double elapsed_time = 0.0;
    int i;
    int id;
    int p;
    int parter_id;
    MPI_Status status;
    if (argc != 2)
    {
        printf ("Need one argument about message size\n");
        return -1;
    }
    int message_size = atoi(argv[1]);
    char *message = malloc(message_size * sizeof(char));

    // printf("message size = %d\n", message_size);
    for (i = 0; i < message_size; i++)
    {
        message[i] = (i % 26) + 65;
    }

    MPI_Init (&argc, &argv);

    /* Start the timer */

    MPI_Comm_rank(MPI_COMM_WORLD, &id);
    MPI_Comm_size(MPI_COMM_WORLD, &p);

    if (p > 2)
    {
        printf("Just support two processors\n");
        return -1;
    }

    MPI_Barrier(MPI_COMM_WORLD);

    for(i = 0; i < round; i++)
    {
        if(id)
        {
            // printf("%d: round %d recieve\n", id, i);
            MPI_Recv(message, message_size, MPI_BYTE, 0, 0, MPI_COMM_WORLD, &status);
            MPI_Send(message, message_size, MPI_BYTE, 0, 0, MPI_COMM_WORLD);
            // printf("%d: round %d send\n", id, i);
        }
        else
        {
            // double tmp = MPI_Wtime();
            elapsed_time -= MPI_Wtime();
            MPI_Send(message, message_size, MPI_BYTE, 1, 0, MPI_COMM_WORLD);
            MPI_Recv(message, message_size, MPI_BYTE, 1, 0, MPI_COMM_WORLD, &status);
            // double tmp1 = MPI_Wtime();
            
            elapsed_time += MPI_Wtime();
            // printf("%d: %d diff = %.6f - %.6f = %.6f ", id, i, tmp1, tmp, (tmp1-tmp));
            // printf("%d: %d acc time = %.6f\n", id, i, elapsed_time);
        }
    }

    if (!id)
    {
        printf("average communication time with %d bytes = %.6f\n", message_size, elapsed_time/(round*2));
        fflush(stdout); 
    }
    MPI_Finalize ();
    free(message);
    return 0;
}