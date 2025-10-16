#!/bin/sh 
#PBS -P ACD112153
#PBS -N hello 
#PBS -q ctest 
#PBS -l select=1:ncpus=1:mpiprocs=128
#PBS -l place=scatter 
#PBS -l walltime=00:01:00 
#PBS -j n 
module purge 
module load intel/2018_u1 
cd $PBS_O_WORKDIR 
echo $PBS_O_WORKDIR 
mpicc -o Test harmonic_sum_arg.c -lm
mpirun ./Test 1000000 100