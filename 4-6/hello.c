#include "mpi.h"
#include <stdio.h>

int main (int argc, char *argv[]) {
   int id;               /* Process rank */
   double elapsed_time = 0.0;

   MPI_Init (&argc, &argv);
   MPI_Comm_rank (MPI_COMM_WORLD, &id);

   MPI_Barrier(MPI_COMM_WORLD);
   elapsed_time -= MPI_Wtime();
   printf ("hello, world, from process %d\n", id);
   fflush (stdout);
   elapsed_time += MPI_Wtime();
   
   if(id == 0)
   {
      printf ("Time_%d: %f\n", id, elapsed_time);
      fflush (stdout);
   }
   MPI_Finalize();
   return 0;
}
