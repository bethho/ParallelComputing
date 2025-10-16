#include <stdio.h>
#include <string.h>
#include <mpi.h>
#include "MyMPI.h"

typedef int dtype;
#define MPI_TYPE MPI_INT

void neighbor_count(int**, int, int, int, int, int*);
void compute_game_of_life(int, int, dtype **, int, int);

int main (int argc, char *argv[]) 
{
    dtype** a;         /* Doubly-subscripted array */
    dtype*  storage;   /* Local portion of array elements */
    dtype*  storage_tmp;   /* Recieve Local portion of array elements */
    int     j;         /* play the game of Life for j iterations */
    int     k;         /* printing the state of the game once every k iterations */
    int     i,g;
    int     id;        /* Process rank */
    int     m;         /* Rows in matrix */
    int     n;         /* Columns in matrix */
    int     p;         /* Number of processes */
    double  time, max_time;
    char* path[20];
    FILE *foutptr;
    MPI_Status status;

    if (argc != 5)
    {
        fprintf(stderr, "Usage: %s <input file> <j> <k> <out file>\n", argv[0]);
        exit(1);
    }

    j = atoi(argv[2]);
    k = atoi(argv[3]);
    MPI_Init (&argc, &argv);
    MPI_Comm_rank (MPI_COMM_WORLD, &id);
    MPI_Comm_size (MPI_COMM_WORLD, &p);

    // read file
    read_row_striped_matrix (argv[1], (void *) &a,
      (void *) &storage, MPI_TYPE, &m, &n, MPI_COMM_WORLD);

    MPI_Barrier (MPI_COMM_WORLD);
    time = 0.0;

    storage_tmp = (dtype *) malloc ((m/p+1) * n * sizeof(dtype));
    for(i = 0; i < j; i++)
    {
        time = -MPI_Wtime();
        // calculate the game of life in this iteration
        
        compute_game_of_life(id, p, a, m, n);
        
        time += MPI_Wtime();
        
        if((i % k) == 0)
        {
            if(id)
            {
                MPI_Send(storage, BLOCK_SIZE(id,p,m)*n, MPI_INT, 0, 0, MPI_COMM_WORLD);
            }
            if(!id)
            {
                // save storage of id=0
                sprintf(path, "%s_%d", argv[4], i);
                foutptr = fopen (path, "w");
                fwrite (&m, sizeof(int), 1, foutptr);
                fwrite (&n, sizeof(int), 1, foutptr);
                fwrite (storage, sizeof(int), BLOCK_SIZE(0,p,m)*n, foutptr);
                // MPI_Recv from id=1 to id=p-1
                for(g = 1; g < p; g++)
                {
                    MPI_Recv(storage_tmp, BLOCK_SIZE(g,p,m)*n, MPI_INT, g, 0, MPI_COMM_WORLD, &status);
                    // save storage of id=g
                    fwrite (storage_tmp, sizeof(int), BLOCK_SIZE(g,p,m)*n, foutptr);
                }
                fclose (foutptr);
            } 
        }
    }
    free(storage_tmp);
    MPI_Reduce (&time, &max_time, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
    if(!id)
        printf("Total time %.6f seconds for %d processors\n", max_time, p);
    MPI_Finalize();
}

void neighbor_count(int** tmp, int rows, int columns, int x, int y, int* neighbor)
{
    int i, j;
    for(i = -1; i < 2; i++)
    {
        for(j = -1; j < 2; j++)
        {
            if(((x+i) >= 0) && ((x+i) < rows) && ((y+j) >= 0) && ((y+j) < columns) && !(i == 0 && j == 0))
            {
                *neighbor += tmp[x+i][y+j];
            }
        }
    }
}

void compute_game_of_life(int id, int p, dtype **a, int m, int n)
{
    int   i, j, k, shift;
    int   offset;   /* Local index of broadcast row */
    int   root;     /* Process controlling row to be bcast */
    int   local_rows;
    int** tmp;      /* the current game of life */
    int   neighbors;
    MPI_Status status;

    if(id < (p-1))
    {
        // send bottom row to id+1
        MPI_Send(a[BLOCK_SIZE(id,p,m)-1], n, MPI_INT, id+1, 0, MPI_COMM_WORLD);
    }
    if(id > 0)
    {
        // send top row to id-1
        MPI_Send(a[0], n, MPI_INT, id-1, 0, MPI_COMM_WORLD);
    }

    local_rows = BLOCK_SIZE(id,p,m);
    if(p > 1)
    {
        if((id == 0) || (id == (p-1)))
        {
            local_rows += 1;
        }
        else
        {
            local_rows += 2;
        }
    }

    tmp = (dtype **) malloc (local_rows * sizeof(dtype *));

    shift = 0;
    if(p > 1)
    {
        if(id > 0)
        {
            // recieve the top row to tmp[0] from id-1
            tmp[0] = malloc(n * sizeof(dtype));
            shift = 1;
            MPI_Recv(tmp[0], n, MPI_INT, id-1, 0, MPI_COMM_WORLD, &status);
        }
        if(id < (p-1))
        {
            // recieve the bottom row to tmp[local_rows-1]
            tmp[local_rows-1] = malloc(n * sizeof(dtype));
            MPI_Recv(tmp[local_rows-1], n, MPI_INT, id+1, 0, MPI_COMM_WORLD, &status);
        }
    }

    for(i = 0; i < BLOCK_SIZE(id,p,m); i++)
    {
        tmp[i+shift] = malloc(n * sizeof(dtype));
        memcpy(tmp[i+shift], a[i], n * sizeof(dtype));
    }

    // the game of life in next iteration
    for(i = 0; i < BLOCK_SIZE(id,p,m); i++)
    {
        k = i + shift;
        for(j = 0; j < n; j++)
        {
            neighbors = 0;
            neighbor_count(tmp, local_rows, n, k, j, &neighbors);
            if(a[i][j]) // Cell is alive
            {
                if((neighbors < 2) || (neighbors > 3))
                {
                    a[i][j] = 0;
                }
            }
            else // Cell is dead
            {
                if (neighbors == 3) {
                    // Cell becomes alive
                    a[i][j] = 1;
                }
            }
        }
    }
    // need free tmp[0] ... tmp[local_rows-1]?
    // for(i = 0; i < local_rows; i++)
    // {
    //     free(tmp[i]);
    // }
    free(tmp);
}
