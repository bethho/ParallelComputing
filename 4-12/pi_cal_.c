/* This program uses Simpson's Rule t o compute pi . */

#include "mpi.h"
#include <stdio.h>
// #include <stdlib.h>
#define MIN(a,b)   ((a)<(b)?(a):(b))
#define n 50 

double f(int i) 
{ 
    double x; 
    x = (double) i / (double) n; 
    return 4.0 / (1.0 + x * x); 
} 
int main (int argc, char *argv[] ) 
{ 
    double area; 
    double area_sum;
    int i;
    int p;
    int id;
    int smaller_size; 
    int larger_size; 
    int size;
    int num_larger_blocks;
    int low_proc_value;
    int high_proc_value;
    double elapsed_time = 0.0;

    MPI_Init (&argc, &argv);
    MPI_Barrier(MPI_COMM_WORLD);
    /* Start timer */

    elapsed_time = -MPI_Wtime();
    MPI_Comm_rank (MPI_COMM_WORLD, &id);
    MPI_Comm_size (MPI_COMM_WORLD, &p);
    
    // data partition
    smaller_size = (n/2) / p;
    larger_size = smaller_size + 1;
    num_larger_blocks = (n/2) % p;
    if (id < num_larger_blocks) size = larger_size;
    else size = smaller_size;
    low_proc_value = 1 + id*smaller_size + MIN(id, num_larger_blocks);
    high_proc_value = low_proc_value + (size-1);

    area = 0;
    // printf("id=%d: low=%d, high=%d\n", id, low_proc_value, high_proc_value);
    for (i = low_proc_value; i <= high_proc_value; i++) 
    {
        area += 4.0*f(2*i-1) + 2*f(2*i);
    }

    MPI_Reduce (&area, &area_sum, 1, MPI_DOUBLE, MPI_SUM, 0,
      MPI_COMM_WORLD);

    if(!id)
    {
        area_sum += f(0 ) - f(n);
        area_sum /= (3.0 * n);
    }
    elapsed_time += MPI_Wtime();
    
    if (!id)
    {
        printf ("Approximation of pi : %13.11f\n", area_sum);
        printf("Total time %.6f second for %d processors\n", elapsed_time, p);
    }
    return 0; 
}