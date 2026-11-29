# porr-tabu

Projekt PORR: Tabu Search, minimalizacja funkcji Rosenbrocka i Woodsa.
Wersja sekwencyjna oraz 4 równoległe: OpenMP, procesy, MPI, GPU.

## Struktura

- `common/` – algorytm (`tabu`), funkcje testowe (`funcs`), sprawdzanie wyniku (`check`), pomiar czasu (`timer.h`)
- `seq/`, `omp/`, `proc/` (fork + pamięć współdzielona), `mpi/`, `gpu/` (CUDA) – programy główne
- `scripts/` – `run.sh` (pomiary), `plot.py` (wykresy przyspieszeń)
- `results/` – wyniki pomiarów (CSV, poza repozytorium)
- `report/` – sprawozdania: `etap1/`, `etap2/`

## Kompilacja

    make seq      # gcc
    make omp      # gcc z OpenMP
    make proc     # gcc
    make mpi      # wymaga mpicc
    make gpu      # wymaga nvcc (CUDA)
    make clean

Binarki powstają w `bin/` jako `tabu_<wersja>`.
