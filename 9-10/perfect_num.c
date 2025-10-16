#include <mpi.h> 
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>

#define MIN(a,b)   ((a)<(b)?(a):(b))
#define MAX(a,b)   ((a)>(b)?(a):(b))
#define size 5
#define add 500
#define BLOCK_SIZE 15000
#define NUMBER_MSG 0 
#define TASK_MSG 1
#define EMPTY_MSG 2

void manager(int, char **, int);
void worker(int, char **, MPI_Comm);
int seq_sieve (int *, int, int, char *, int, int, int);

int main (int argc , char *argv[] ) { 
    int id ; /* Proces s ran k */
    int p; /* Number o f processe s */ 
    double elapsed_time;
    MPI_Comm worker_comm; /* Workers-onl y communicato r */ 
    void manager(int, char **, int) ; 
    void worker(int, char **, MPI_Comm); 
    MPI_Init(&argc, &argv); 
    MPI_Comm_rank(MPI_COMM_WORLD, &id); 
    MPI_Comm_size(MPI_COMM_WORLD, &p); 

    if(argc != 3){
        printf("%s <n> <N>\n", argv[0]);
    }
    else if(p < 2) { 
        printf ("Program needs at least two processes\n") ; 
    } else { 
        MPI_Barrier(MPI_COMM_WORLD);
        elapsed_time = -MPI_Wtime();
        if (!id ) { 
            MPI_Comm_split(MPI_COMM_WORLD, MPI_UNDEFINED, id, &worker_comm); 
            manager(argc, argv, p); 
        } else { 
            MPI_Comm_split(MPI_COMM_WORLD, 0, id , &worker_comm); 
            worker(argc, argv, worker_comm);
        }
        MPI_Barrier(MPI_COMM_WORLD);
        elapsed_time += MPI_Wtime();
        if (!id )
        {
            printf("Total time = %.6f second for %d processors\n", elapsed_time, p);
        }
    }
    MPI_Finalize( ) ; 
    return 0; 
}

void manager(int argc, char *argv[], int p)
{
    int num_per_num;
    int N;
    int tasks;
    int terminated;
    int num;
    int acc_num;
    int acc_range;
    int assign_cnt;
    int *assigned;
    int **arr_value;
    int *arr_num;
    int *buffer;
    int src, tag;
    MPI_Status status;
    int i, j, k;
    int range[2];
    // int tasks;

    num_per_num = atoi(argv[1]);
    N = atoi(argv[2]);
    tasks = N / size;
    tasks = ((N % size) != 0) ? (tasks+1) : tasks;
    terminated = 0;
    acc_num = 0;
    acc_range = 0;
    assign_cnt = 0;
    assigned = (int *) malloc(p * sizeof(int));
    arr_num = (int *) malloc(tasks * sizeof(int));
    arr_value = (int **) malloc(tasks * sizeof(int *));
    buffer = (int *) malloc(num_per_num * sizeof(int));

    for(i = 0; i < tasks; i++)
    {
        arr_num[i] = -1;
    }

    do
    {
        MPI_Recv(buffer , num_per_num , MPI_INT, MPI_ANY_SOURCE, MPI_ANY_TAG, MPI_COMM_WORLD, &status);
        src = status.MPI_SOURCE;
        tag = status.MPI_TAG;
        if (tag == NUMBER_MSG)
        {
            MPI_Get_count(&status, MPI_INT, &num);
            arr_num[assigned[src]] = num;
            arr_value[assigned[src]] = (int *) malloc(num * sizeof(int));
            for(i = 0; i < num; i++)
            {
                arr_value[assigned[src]][i] = buffer[i];
            }

            if(acc_range < assigned[src])
            {
                for(i = acc_range; i < assigned[src]; i++)
                {   
                    if(arr_num[assigned[src]] == -1)
                        break;
                    acc_range++;
                    acc_num += num;
                }
            }
            // printf("master task %d: acc_num=%d, acc_range=%d, assign_cnt=%d\n", assigned[src], acc_num, acc_range, assign_cnt);
        }
        if((acc_num < num_per_num) && (assign_cnt < tasks))
        {
            range[0] = MAX(assign_cnt*size, 2);
            range[1] = MIN((assign_cnt + 1)*size-1, N);
            // printf("manager: range = [%d, %d]\n", range[0], range[1]);
            MPI_Send(range, 2, MPI_INT, src, TASK_MSG, MPI_COMM_WORLD);
            assigned[src] = assign_cnt;
            assign_cnt++;
        }
        else
        {
            MPI_Send(NULL, 0, MPI_INT, src, TASK_MSG, MPI_COMM_WORLD);
            terminated++;
        }
    } while (terminated < (p-1));
    
    // print prefect numbers
    i = 1;
    for(j = 0; j < tasks; j++)
    {
        for(k = 0; k < arr_num[j]; k++)
        {
            int n = arr_value[j][k];
            uint64_t value = ((int) pow(2, n)) -1;
            // printf("value=%d\n", value);
            value = value * ((int) pow(2, n-1));
            printf("%ld\n", value);
            i++;
            if(i > num_per_num)
                break;
        }
        if(i > num_per_num)
                break;
    }
}

void worker(int argc, char *argv[], MPI_Comm worker_comm)
{
    MPI_Request pending;        /* Handle for MPI_Isend */ 
    MPI_Status status;
    int num_per_num;
    int range[2];
    int value;
    int per_count;
    int i, j;
    int *perfect_num_arr;
    int sqrt_n;
    int odd;
    int r;
    int tmp;
    int num;
    int id;
    MPI_Comm_rank(MPI_COMM_WORLD, &id);
    
    num_per_num = atoi(argv[1]);
    MPI_Isend (NULL, 0, MPI_INT, 0, EMPTY_MSG, MPI_COMM_WORLD, &pending);
    perfect_num_arr = (int *) malloc (num_per_num * sizeof(int));

    while(1)
    {
        MPI_Probe(0, TASK_MSG, MPI_COMM_WORLD, &status) ; 
        MPI_Get_count(&status, MPI_INT, &num);
        if(!num)
        {
            break;
        }

        MPI_Recv(range, 2, MPI_INT, 0, TASK_MSG, MPI_COMM_WORLD, &status);
        per_count = 0;
        // printf("worker %d: range = [%d, %d]\n", id, range[0], range[1]);
        for (i = range[0]; i <= range[1]; i++)
        {
            value = ((int) pow(2, i)) -1;
            sqrt_n = (int) sqrt((double) value);
            odd = (sqrt_n - 1)/2;
            r = 1;
            
            j = 1;
            while((r != 0) && (j <= odd))
            {
                tmp = 2*j+1;
                r = value % tmp;
                j++;
            }

            if(r != 0)
            {
                perfect_num_arr[per_count] = i;
                per_count++;
            }
        }
        MPI_Send(perfect_num_arr, per_count, MPI_INT, 0, NUMBER_MSG, MPI_COMM_WORLD);
    }
}