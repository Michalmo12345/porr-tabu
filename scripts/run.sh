#!/usr/bin/env bash
# Pomiary czasu; wyniki trafiaja do results/<wersja>.csv.
#
# Uzycie: scripts/run.sh [seq|omp|proc|all]
# Zmienne: SIZES_ROSENBROCK, SIZES_WOODS, THREADS, REPS
# Najwieksze n dobrane tak, zeby wersja sekwencyjna liczyla ok. 2 minut.
set -euo pipefail

cd "$(dirname "$0")/.."

SIZES_ROSENBROCK=${SIZES_ROSENBROCK:-"100 200 300 440"}
SIZES_WOODS=${SIZES_WOODS:-"100 200 300 400"}
THREADS=${THREADS:-"1 2 4 8 16"}
REPS=${REPS:-2}
HEADER="version,func,n,threads,iters,converged,time_s,f_start,f_best,dist_opt,ok"

mkdir -p results

sizes_for() {
    case "$1" in
        rosenbrock) echo "$SIZES_ROSENBROCK" ;;
        woods)      echo "$SIZES_WOODS" ;;
    esac
}

run_seq() {
    make -s seq
    local out=results/seq.csv
    echo "$HEADER" > "$out"
    for f in rosenbrock woods; do
        for n in $(sizes_for "$f"); do
            for r in $(seq "$REPS"); do
                bin/tabu_seq "$f" "$n" | tee -a "$out"
            done
        done
    done
}

run_omp() {
    make -s omp
    local out=results/omp.csv
    echo "$HEADER" > "$out"
    for f in rosenbrock woods; do
        for n in $(sizes_for "$f"); do
            for t in $THREADS; do
                for r in $(seq "$REPS"); do
                    OMP_NUM_THREADS=$t OMP_PROC_BIND=close \
                        bin/tabu_omp "$f" "$n" | tee -a "$out"
                done
            done
        done
    done
}

run_proc() {
    make -s proc
    local out=results/proc.csv
    echo "$HEADER" > "$out"
    for f in rosenbrock woods; do
        for n in $(sizes_for "$f"); do
            for t in $THREADS; do
                for r in $(seq "$REPS"); do
                    PROC_NUM=$t bin/tabu_proc "$f" "$n" | tee -a "$out"
                done
            done
        done
    done
}

case "${1:-all}" in
    seq) run_seq ;;
    omp) run_omp ;;
    proc) run_proc ;;
    all) run_seq; run_omp; run_proc ;;
    *) echo "nieznana wersja: $1" >&2; exit 1 ;;
esac
