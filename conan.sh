#!/bin/bash
#SBATCH --job-name="conan"
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=128
#SBATCH --time=00:30:00
#SBATCH --partition=thin_course
#SBATCH --output=conan_%j.out
#SBATCH --error=conan_%j.err

module load 2025
module load GCCcore-14.2.0

echo "Conan parallelism"
echo

cores=(1 2 4 8 16 32 64 128)

for ncores in "${cores[@]}";do

  echo "CPUS: " $ncores
  echo "CPUS: " $ncores >&2
  ./conan -t $ncores
  echo "DONE "
done
