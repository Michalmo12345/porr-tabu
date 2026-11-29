# porr-tabu

Projekt PORR: Tabu Search, minimalizacja funkcji Rosenbrocka i Woodsa.
Wersja sekwencyjna oraz 4 równoległe: OpenMP, procesy, MPI, GPU.

Zasady pracy, interfejs programów i format sprawozdań: **[AGENTS.md](AGENTS.md)**.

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

## Algorytm (wspólny dla wszystkich wersji)

Funkcje z Dodatku: **Extended Rosenbrock** (nr 4, n parzyste) i **Woods** (nr 2, n podzielne przez 4),
punkty startowe jak w Dodatku, optimum x* = (1, …, 1), f* = 0.

- Sąsiedztwo: 2n ruchów – każda współrzędna d zmieniana o ±step[d].
- W każdej iteracji wykonywany jest najlepszy dopuszczalny ruch; ruch odwrotny trafia na listę tabu
  (`tenure` iteracji); aspiracja – ruch tabu dozwolony, jeśli poprawia najlepsze f.
- Krok adaptacyjny dla każdej współrzędnej (rośnie po udanym ruchu, maleje w minimum lokalnym).
- **Kryterium Cauchy'ego**: stop, gdy ‖x(k+1) − x(k)‖ ≤ max step[d] < eps (1e-8).
- Poprawność: ponowne obliczenie f oraz norma euklidesowa ‖x − x*‖ (kolumna `dist_opt`), poza pomiarem czasu.

Pętla główna to `tabu_run()` w `common/tabu.c`. Wersja równoległa podmienia tylko funkcję
szukającą najlepszego sąsiada (`tabu_best_fn`) – sekwencyjna to `tabu_best_seq()`.
Remisy rozstrzygane są na korzyść mniejszego indeksu ruchu, więc każda wersja daje
**identyczny** wynik jak sekwencyjna.

## Uruchamianie i pomiary

    bin/tabu_seq rosenbrock 200
    OMP_NUM_THREADS=8 bin/tabu_omp woods 200 --verify   # --verify: porównanie z seq

    scripts/run.sh all                                  # seq + omp -> results/*.csv
    uv run --with matplotlib python scripts/plot.py results/omp.csv results/seq.csv

Wyjście (CSV): `version,func,n,threads,iters,converged,time_s,f_start,f_best,dist_opt,ok`.
Przyspieszenie S(n, p) = T(n, 1) / T(n, p), gdzie T(n, 1) to czas `tabu_seq`.
