/* Wersja sekwencyjna.
 *
 * Uzycie: tabu_seq <rosenbrock|woods> <n> [max_iter]
 * Wyjscie (CSV): version,func,n,threads,iters,converged,time_s,f_start,f_best,dist_opt,ok
 * Czas mierzony jest tylko dla algorytmu (bez sprawdzania wyniku).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "funcs.h"
#include "tabu.h"
#include "timer.h"

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "uzycie: %s <rosenbrock|woods> <n> [max_iter]\n", argv[0]);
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
    if (argc > 3) p.max_iter = atoi(argv[3]);

    double *x = malloc(sizeof(double) * n);
    tabu_start_point(fname, x, n);

    double t0 = timer_now();
    tabu_result r = tabu_run(f, &p, x, tabu_best_seq);
    double t = timer_now() - t0;

    int ok = check_result(fname, x, n, r.f_best, r.f_start);

    printf("seq,%s,%d,1,%d,%d,%.6f,%.10g,%.10g,%.6g,%d\n",
           fname, n, r.iters, r.converged, t,
           r.f_start, r.f_best, check_dist_to_opt(x, n), ok);

    free(x);
    return ok ? 0 : 2;
}
