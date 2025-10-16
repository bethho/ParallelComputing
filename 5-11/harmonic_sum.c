#include "mpi.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define MIN(a,b)   ((a)<(b)?(a):(b))
#define MAX(a,b)   ((a)>(b)?(a):(b))
#define int_digit 9

main (int argc, char *argv[])
{
    int n;                      /* the number of harmonic sequence */
    int d;                      /* the digit of precision */
    int arr_s;                  /* the size of array */
    int arr_d;                  /* the precision of element of array */
    int size;                   /* Number of elements in 'primes' */
    int smaller_size, num_larger_blocks;
    int low_value, high_value;
    int *arr;
    int *arr_sum;

    double elapsed_time;        /* Elapsed wall clock time */
    int id;                     /* Process ID number */
    int p;                      /* Number of processes */
    int r;                      /* reminder */
    int i;
    int j, g;
    int k;                      /* the index of precision */
    int base;
    int digit_max;
    MPI_Status status;          /* Result of receive */

    MPI_Init (&argc, &argv);
    MPI_Comm_rank (MPI_COMM_WORLD, &id);
    MPI_Comm_size (MPI_COMM_WORLD, &p);

    // query n, d
    if(!id)
    {
        printf("Please input n?");
        scanf("%d", &n);
        printf("n = %d\n", n);
        if(n > (1 << 30))
        {
            printf("n need less than (1 << 30)\n");
            MPI_Finalize();
            exit (1);
        }

        printf("Please input d?");
        scanf("%d", &d);
        printf("d = %d\n", d);
    }
    MPI_Barrier(MPI_COMM_WORLD);

    /* Start timer */
    elapsed_time = -MPI_Wtime();
    MPI_Bcast(&n,  1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&d,  1, MPI_INT, 0, MPI_COMM_WORLD);

    // calculate the precision of the element of the array
    arr_d = int_digit - ((int) log10((double) p) + 1);
    arr_s = 1 + d/arr_d;
    if(d % arr_d)
    {
        arr_s += 1;
    }

    // arr[0] is integer, arr[1]-arr[arr_s-1] is decimals
    arr = malloc(arr_s * sizeof(int));
    // initial arr 0
    for(i = 0; i < arr_s; i++)
    {
        arr[i] = 0;
    }

    // the max value of the decimals element of array
    digit_max = (int) pow(10.0, (double)(arr_d));

    smaller_size = n/p;
    num_larger_blocks = n % p;
    if (id < num_larger_blocks) size = smaller_size + 1;
    else size = smaller_size;

    // value 1, 2, ..., n
    low_value = 1 + id*smaller_size + MIN(id, num_larger_blocks);
    high_value = low_value + (size - 1);

    for(i = low_value; i < (high_value+1); i++)
    {
        arr[0] += (1/i);
        r = 1 % i;
        k = 0;
        for(j = 1; j < arr_s; j++)
        {
            base = digit_max/10;
            while((r > 0) && (k < arr_d*j) && (base >= 1))
            {
                arr[j] += ((10*r)/i)*base;
                r = (10*r) % i;
                base = base / 10;
                k++;
                g = j;

                // check whether the element carry
                while((g > 0) && (arr[g] > digit_max))
                {
                    arr[g-1] += (arr[g]/digit_max);
                    arr[g] = arr[g] % digit_max;
                    g--;
                }
            }
            
            if(r == 0) break;
        }
    }

    // printf("id=%d, sum([%d-%d]) = %d,", id, low_value, high_value, arr[0]);
    // for(i = 1; i < arr_s; i++)
    // {
    //     if (i == (arr_s - 1))
    //     {
    //         g = arr_d*(arr_s-1) - d;
    //         printf("%d,", arr[i]/((int) pow(10.0, (double)g)));
    //     }
    //     else
    //     {
    //         printf("%d,", arr[i]);
    //     }
    // }
    // printf("\n");

    arr_sum = malloc(arr_s * sizeof(int));
    MPI_Reduce (arr, arr_sum, arr_s, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD);

    if(!id)
    {
        // printf("id=%d, sum = %d,", id, arr_sum[0]);
        // for(i = 1; i < arr_s; i++)
        // {
        //     if (i == (arr_s - 1))
        //     {
        //         g = arr_d*(arr_s-1) - d;
        //         printf("%d,", arr_sum[i]/((int) pow(10.0, (double)g)));
        //     }
        //     else
        //     {
        //         printf("%d,", arr_sum[i]);
        //     }
        // }
        // printf("\n");

        // check whether the element carry
        g = arr_s-1;
        while((g > 0) && (arr_sum[g] > digit_max))
        {
            arr_sum[g-1] += (arr_sum[g]/digit_max);
            arr_sum[g] = arr_sum[g] % digit_max;
            g--;
        }
        elapsed_time += MPI_Wtime();

        // print result
        printf("S_%d = %d.", n, arr_sum[0]);
        for(i = 1; i < arr_s; i++)
        {
            if (i == (arr_s - 1))
            {
                g = arr_d*(arr_s-1) - d;
                printf("%d", arr_sum[i]/((int) pow(10.0, (double)g)));
            }
            else
            {
                printf("%d", arr_sum[i]);
            }
        }
        printf("\n");
        printf("The total time = %.6f second\n", elapsed_time);
    }

    MPI_Finalize();
    free(arr);
    free(arr_sum);
}

