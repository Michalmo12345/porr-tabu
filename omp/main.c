/* Wersja OpenMP.
 *
 * Zrownoleglona jest petla po 2n sasiadach biezacego punktu (parallel for)
 * z redukcja argmin - wlasna redukcja OpenMP na parze (wartosc, indeks ruchu).
 * Remisy rozstrzygane sa na korzysc mniejszego indeksu, wiec wynik jest
 * identyczny dla kazdej liczby watkow i zgodny z wersja sekwencyjna.
 *
 * Uzycie: tabu_omp <rosenbrock|woods> <n> [max_iter] [--verify]
 * Liczba watkow: OMP_NUM_THREADS.
 * Wyjscie (CSV): version,func,n,threads,iters,converged,time_s,f_start,f_best,dist_opt,ok
 */
#include <math.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "funcs.h"
#include "tabu.h"
#include "timer.h"

typedef struct {
    double v;
    int    m;
} argmin_t;

static inline argmin_t argmin_pick(argmin_t a, argmin_t b)
{
    if (b.v < a.v || (b.v == a.v && b.m >= 0 && (a.m < 0 || b.m < a.m)))
        return b;
    return a;
}

#pragma omp declare reduction(argmin : argmin_t : omp_out = argmin_pick(omp_out, omp_in)) \
    initializer(omp_priv = (argmin_t){ INFINITY, -1 })

static int tabu_best_omp(const tabu_ctx *ctx, double *f_out)
{
    const int n = ctx->n;
    argmin_t best = { INFINITY, -1 };

    #pragma omp parallel
    {
        /* prywatna kopia punktu dla kazdego watku */
        double *buf = malloc(sizeof(double) * n);
        memcpy(buf, ctx->x, sizeof(double) * n);

        #pragma omp for schedule(static) reduction(argmin : best)
        for (int m = 0; m < 2 * n; m++) {
            double v = tabu_eval_move(ctx, buf, m);
            if (tabu_admissible(ctx, m, v)) {
                argmin_t c = { v, m };
                best = argmin_pick(best, c);
            }
        }

        free(buf);
    }

    *f_out = best.v;
    return best.m;
}

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "uzycie: %s <rosenbrock|woods> <n> [max_iter] [--verify]\n", argv[0]);
        return 1;
    }
    const char *fname = argv[1];
    int n = atoi(argv[2]);
    func_t f = func_by_name(fname);
    int div = (f == woods) ? 4 : 2;
    if (!f || n < div || n % div != 0) {
        fprintf(stderr, "bledna funkcja lub n (rosenbrock: n parzyste, woods: n podzielne przez 4)\n");
        return 1;
    }

    tabu_params p = tabu_default_params(n);
    int verify = 0;
    for (int i = 3; i < argc; i++) {
        if (strcmp(argv[i], "--verify") == 0) verify = 1;
        else p.max_iter = atoi(argv[i]);
    }

    double *x = malloc(sizeof(double) * n);
    tabu_start_point(fname, x, n);

    double t0 = timer_now();
    tabu_result r = tabu_run(f, &p, x, tabu_best_omp);
    double t = timer_now() - t0;

    int ok = check_result(fname, x, n, r.f_best, r.f_start);

    if (verify) {
        /* porownanie z wersja sekwencyjna - wynik musi byc identyczny */
        double *xs = malloc(sizeof(double) * n);
        tabu_start_point(fname, xs, n);
        tabu_result rs = tabu_run(f, &p, xs, tabu_best_seq);
        int same = rs.f_best == r.f_best && rs.iters == r.iters
                   && memcmp(xs, x, sizeof(double) * n) == 0;
        fprintf(stderr, "verify: seq f=%.12g omp f=%.12g -> %s\n",
                rs.f_best, r.f_best, same ? "ZGODNE" : "ROZNE");
        ok = ok && same;
        free(xs);
    }

    printf("omp,%s,%d,%d,%d,%d,%.6f,%.10g,%.10g,%.6g,%d\n",
           fname, n, omp_get_max_threads(), r.iters, r.converged, t,
           r.f_start, r.f_best, check_dist_to_opt(x, n), ok);

    free(x);
    return ok ? 0 : 2;
}
