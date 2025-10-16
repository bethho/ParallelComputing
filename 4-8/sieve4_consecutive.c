/*
 *   Sieve of Eratosthenes
 *
 *   This MPI program computes the number of prime numbers less than N, where
 *   N is a command-line argument.
 *
 *   Enhancements:
 *      Only odd integers are represented
 *      Each process finds its own prime sieve values: no broadcast step
 *      Large array considered one cache block at a time to improve hit rate
 *
 *   Programmer: Michael J. Quinn
 *
 *   Last modification: 6 September 2001
 */

#include "mpi.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define MIN(a,b)   ((a)<(b)?(a):(b))
#define BLOCK_SIZE 15000

main (int argc, char *argv[])
{
   int blocks;                 /* Number of blocks in subarray */
   int current_prime;          /* Prime currently used as sieve value */
   double elapsed_time;        /* Elapsed wall clock time */
   int els;                    /* Global total of elements in 'primes' */
   int global_count;           /* Total number of primes up through n */
   int high_block_index;       /* Last index of block being sieved */
   int high_block_value;       /* Value of last element of block being sieved */
   int high_proc_value;        /* Integer represented by last el in 'primes' */
   int i;
   int id;                     /* Process ID number */
   int index;                  /* Location of first multiple of 'current_prime'
                                  in array 'primes' */
   int j;
   int k;
   int larger_size;            /* Larger subarray size */
   int low_block_index;        /* First index of block being sieved */
   int low_block_value;        /* Value of 1st element of block being sieved */
   int low_proc_value;         /* Integer represented by 1st el in 'primes' */
   int n;                      /* Upper limit of sieve */
   int num_larger_blocks;      /* Number of processes with larger subarrays */
   int p;                      /* Number of processes */
   int consecutive_odd_count;  /* Number of consecutive odd in 'prime and border' */
   char *primes;               /* Process's portion of integers 3,5,...,n */
   int size;                   /* Number of elements in 'primes' */
   int small_prime_array_size; /* Number of elements in 'small_primes' */
   int small_prime_count;      /* Number of odd primes through sqrt(n) */
   int *small_prime_values;    /* List of odd primes up to sqrt(n) */
   char *small_primes;         /* Used to sieve odd primes up to sqrt(n) */
   int smaller_size;           /* Smaller subarray size */
   int sqrt_n;                 /* Square root of n, rounded down */
   int tmp;                    /* temporary index of previous prime number */
   MPI_Status status;          /* Result of receive */
   
   MPI_Init (&argc, &argv);
   MPI_Barrier(MPI_COMM_WORLD);

   /* Start timer */

   elapsed_time = -MPI_Wtime();
   n = atoi (argv[1]);
   MPI_Comm_rank (MPI_COMM_WORLD, &id);
   MPI_Comm_size (MPI_COMM_WORLD, &p);
   sqrt_n = (int) sqrt((double) n);
   // just remain odd numbers
   small_prime_array_size = (sqrt_n - 1)/2;
   small_primes = (char *) malloc (small_prime_array_size);
   small_prime_count = seq_sieve (small_primes, small_prime_array_size, sqrt_n);
   // the prime numbers < sqrt_n exclude 2
   small_prime_values = (int *) malloc (small_prime_count * sizeof(int));
   j = 0;
   for (i = 0; i < small_prime_array_size; i++)
      if (small_primes[i]) {
         small_prime_values[j++] = 2*i+3;
      }
   // printf("the size of small_prime = %d\n", small_prime_count);
   // data partition
   els = (n-1) / 2;
   smaller_size = els / p;
   larger_size = smaller_size + 1;
   num_larger_blocks = els % p;
   if (id < num_larger_blocks) size = larger_size;
   else size = smaller_size;
   // the smallest odd number of block
   low_proc_value = 2*(id*smaller_size + MIN(id, num_larger_blocks)) + 3;
   high_proc_value = low_proc_value + 2 * (size-1);
   // printf("processor %d: low= %d, high= %d\n", id, low_proc_value, high_proc_value);
   primes = (char *) malloc (size);

   // BLOCK_SIZE view as the size of catch
   blocks = size / BLOCK_SIZE;
   if (BLOCK_SIZE * blocks < size) blocks++;
   consecutive_odd_count = 0;
   tmp = -1;
   for (i = 0; i < blocks; i++) {
      low_block_index = i * BLOCK_SIZE;
      high_block_index = ((i + 1) * BLOCK_SIZE) - 1;
      if (high_block_index > size-1) high_block_index = size-1;
      for (j = low_block_index; j <= high_block_index; j++) primes[j] = 1;
      low_block_value = low_proc_value + 2*low_block_index;
      high_block_value = low_proc_value + 2*high_block_index;
      for (j = 0; j < small_prime_count; j++) {
         current_prime = small_prime_values[j];
         // if( id == 5)
         // {
         //    printf("id_%d: current_prime=%d, small_prime_count=%d\n", id, current_prime, small_prime_count);
         // }
         if (current_prime * current_prime > low_block_value)
            index = low_block_index +
               (current_prime * current_prime - low_block_value)/2;
         else {
            int r = low_block_value % current_prime;
            if (!r) index = low_block_index;
            else if ((current_prime - r) & 1)
               index = low_block_index + (2*current_prime - r)/2;
            else index = low_block_index + (current_prime - r)/2;
         }
         // if( id == 5)
         // {
         //    printf("id_%d: current_prime=%d, low_block_value=%d, index=%d\n", id, current_prime, low_block_value, index);
         //    fflush(stdout);
         // }
         if (index > high_block_index) continue; // no use break;
         for (k = index; k <= high_block_index; k+= current_prime)
            primes[k] = 0;
      }

      // // send wether the first odd number is the prime to id-1
      // if((low_block_index == 0) && (p > 1))
      // {
      //    if(id)
      //    {
      //       MPI_Send(primes, 1, MPI_BYTE, id-1, 0, MPI_COMM_WORLD);
      //    }
      // }
      for (j = low_block_index; j <= high_block_index; j++)
      {
         if (primes[j])
         {
            // if(id == (5))
            //    printf("id_%d: the value primes[%d] = %d\n", id, j, low_proc_value+2*j);
            
            if((tmp > -1) && (j - tmp) == 1)
            {
               consecutive_odd_count++;
               // printf("id_%d: the value primes[%d] = %d, acc = %d", id, j, low_proc_value+2*j, consecutive_odd_count);
            }
            tmp = j;
         }
      }
   }
   // printf("id=%d: inner consecutive_odd_count = %d\n", id, consecutive_odd_count);
   if(p > 1)
   {
      // send wether the first odd number is the prime to id-1
      if(id)
      {
         MPI_Send(primes, 1, MPI_BYTE, id-1, 0, MPI_COMM_WORLD);
      }
   
      // get whether the first odd number of id+1 is prime
      char prime = 0;
      if(id < (p-1))
      {
         MPI_Recv(&prime, 1, MPI_BYTE, id+1, 0, MPI_COMM_WORLD, &status);
         // check wether the broder is consecutive odd number
         // printf("Recv from %d: %d = %d\n", id+1, high_proc_value+2, prime);
         if(prime && (tmp == (size-1)))
         {
            consecutive_odd_count++;
         }
      }
      // printf("id=%d: consecutive_odd_count = %d\n", id, consecutive_odd_count);
   }

   MPI_Reduce (&consecutive_odd_count, &global_count, 1, MPI_INT, MPI_SUM, 0,
      MPI_COMM_WORLD);
   // if (!id) global_count++;   /* To account for only even prime, 2 */
   elapsed_time += MPI_Wtime();
   if (!id) {
      printf ("Total consecutive odd count is %d\n", global_count);
      printf ("SIEVE_ODD_NO_BCAST_CACHE(p = %d) %.6f\n",
         p, elapsed_time);
   }
   MPI_Finalize();
   free(small_primes);
   free(small_prime_values);
   free(primes);
   return 0;
}

seq_sieve (char *small_primes, int small_prime_array_size, int sqrt_n)
{
   int i, j;
   int prime_index;
   int prime_value;
   int count;

   /* small_primes[i] represents integer 2i+3 */

   for (i = 0; i < small_prime_array_size; i++) small_primes[i] = 1;
   prime_index = 0;
   prime_value = 3;
   while (prime_value * prime_value <= sqrt_n) {
      j = prime_value * prime_value / 2 - 1;
      while (j < small_prime_array_size) {
         small_primes[j] = 0;
         j += prime_value;
      }
      while (small_primes[++prime_index] == 0);
      prime_value = 2*prime_index + 3;
   }
   count = 0;
   for (i = 0; i < small_prime_array_size; i++)
      if (small_primes[i] == 1) {
         count++;
      }
   return count;
}
