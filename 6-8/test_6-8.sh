#!/bin/sh 
#PBS -P ACD112153
#PBS -N hello 
#PBS -q ctest 
#PBS -l select=1:ncpus=1:mpiprocs=2
#PBS -l place=scatter 
#PBS -l walltime=00:01:00 
#PBS -j n 
module purge 
module load intel/2018_u1 
cd $PBS_O_WORKDIR 
echo $PBS_O_WORKDIR 
mpicc -o Test ping_pong.c
# echo "Test Lambdq: time is $(date)"
mpirun ./Test 1
# echo "Test 1000000 Byte: time is $(date)"
mpirun ./Test 1000000
# echo "Test 2000000 Byte: time is $(date)"
mpirun ./Test 2000000
# echo "Test 4000000 Byte: time is $(date)"
mpirun ./Test 4000000
# echo "Test 8000000 Byte: time is $(date)"
mpirun ./Test 8000000
# echo "Test 16000000 Byte: time is $(date)"
mpirun ./Test 16000000
# Test 32000000 Byte
mpirun ./Test 32000000