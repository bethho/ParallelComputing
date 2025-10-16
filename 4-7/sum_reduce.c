#include "mpi.h"
#include <stdio.h>

int main (int argc, char *argv[]) {
   int sum;            /* Solutions found by this proc */
   int global_sum;     /* Total number of solutions */
   int i;
   int id;               /* Process rank */
   int p;                /* Number of processes */
   double elapsed_time;  /* Time to find, count solutions */

   MPI_Init (&argc, &argv);

   /* Start timer */
   MPI_Barrier (MPI_COMM_WORLD);
   elapsed_time = - MPI_Wtime();

   MPI_Comm_rank (MPI_COMM_WORLD, &id);
   MPI_Comm_size (MPI_COMM_WORLD, &p);

   sum = id + 1;

   MPI_Reduce (&sum, &global_sum, 1, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD); 
   // printf ("Process %d is done\n", id);
   // fflush (stdout);

   /* Stop timer */
   elapsed_time += MPI_Wtime();
   
   if (!id) {
      printf ("Execution time %8.6f\n", elapsed_time);
      fflush (stdout);
   }
   
   MPI_Finalize();
   if (!id) printf ("Global sum is %d\n", global_sum);
   return 0;
}

