#include <stdio.h>
#include <stdlib.h> // random
#include <string.h>
#include <mpi.h>
#include <math.h>

#define MIN(a,b)   ((a)<(b)?(a):(b))

main (int argc, char *argv[])
{
    int n;                      /* the number of harmonic sequence */
    int sample_points;
    double s;                   /* edge length */
    double d;                   /* diameter */
    double distance;

    double x, y, z;             /* sample coordinate */
    double elapsed_time;        /* Elapsed wall clock time */
    int id;                     /* Process ID number */
    int p;                      /* Number of processes */
    int r;                      /* reminder */
    int i;
    int j, g;
    int num_larger_blocks;
    int sample_per_processor;
    int count;
    int count_total;
    double volume;

    if (argc != 4)
    {
        printf ("%s <n> <s> <d>\n", argv[0]);
        return -1;
    }

    sample_points = atoi(argv[1]);
    s             = atof(argv[2]);
    d             = atof(argv[3]);

    MPI_Init (&argc, &argv);
    MPI_Comm_rank (MPI_COMM_WORLD, &id);
    MPI_Comm_size (MPI_COMM_WORLD, &p);

    if(!id) printf("sample_points = %d, s = %.5f, d = %.5f\n", sample_points, s, d);

    num_larger_blocks = n % p;
    sample_per_processor = sample_points / p + MIN(num_larger_blocks, id);
    srand(id);
    count = 0;
    MPI_Barrier(MPI_COMM_WORLD);

    /* Start timer */
    elapsed_time = -MPI_Wtime();
    for (i = 0; i < sample_per_processor; i++)
    {
        x = (double)rand() / RAND_MAX * s;
        y = (double)rand() / RAND_MAX * s;
        z = (double)rand() / RAND_MAX * s;

        // distance calculate
        distance = sqrt(3) * sqrt(x*x + y*y + z*z);
        distance = (x + y + z) / distance;
        distance = sin(acos(distance));
        distance = distance * sqrt(x*x + y*y + z*z);

        // if(!id) printf("x=%.5f, y=%.5f, z=%.5f, dis=%.5f\n", x, y, z, distance);

        if (distance > d/2)
        {
            count++;
        }
    }

    MPI_Reduce(&count, &count_total, 1, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD);

    if(!id)
    {
        volume = s * s * s * count_total / sample_points;
        elapsed_time += MPI_Wtime();
        printf("The volume = %.5f, the total time = %.6f seconds for %d processors\n", volume, elapsed_time, p);
    }

    MPI_Finalize();
}