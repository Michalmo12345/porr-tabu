#include "tabu.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "funcs.h"

tabu_params tabu_default_params(int n)
{
    tabu_params p;
    p.n        = n;
    p.max_iter = 100000000;
    p.tenure   = 7;
    p.step0    = 0.1;
    p.step_max = 1.0;
    p.eps      = 1e-8;
    return p;
}

void tabu_start_point(const char *func, double *x, int n)
{
    int woods_fn = strcmp(func, "woods") == 0;
    for (int i = 0; i < n; i++) {
        if (woods_fn)
            x[i] = (i % 2 == 0) ? -3.0 : -1.0;
        else
            x[i] = (i % 2 == 0) ? -1.2 : 1.0;
    }
}

double tabu_eval_move(const tabu_ctx *ctx, double *buf, int m)
{
    int d = m >> 1;
    double old = buf[d];
    buf[d] = old + ((m & 1) ? ctx->step[d] : -ctx->step[d]);
    double v = ctx->f(buf, ctx->n);
    buf[d] = old;
    ctx->worse[m] = v >= ctx->f_cur;
    return v;
}

int tabu_admissible(const tabu_ctx *ctx, int m, double fval)
{
    return ctx->iter >= ctx->tabu_until[m] || fval < ctx->f_best;
}

int tabu_best_seq(const tabu_ctx *ctx, double *f_out)
{
    int n = ctx->n;
    double *buf = malloc(sizeof(double) * n);
    memcpy(buf, ctx->x, sizeof(double) * n);

    int best_m = -1;
    double best_v = INFINITY;
    for (int m = 0; m < 2 * n; m++) {
        double v = tabu_eval_move(ctx, buf, m);
        if (tabu_admissible(ctx, m, v) && v < best_v) {
            best_v = v;
            best_m = m;
        }
    }
    free(buf);
    *f_out = best_v;
    return best_m;
}

tabu_result tabu_run(func_t f, const tabu_params *p, double *x, tabu_best_fn best)
{
    int n = p->n;
    double *cur = malloc(sizeof(double) * n);
    double *step = malloc(sizeof(double) * n);
    int *tabu_until = calloc(2 * (size_t)n, sizeof(int));
    unsigned char *worse = malloc(2 * (size_t)n);
    memcpy(cur, x, sizeof(double) * n);
    for (int d = 0; d < n; d++) step[d] = p->step0;

    tabu_result r;
    r.f_start   = f(cur, n);
    r.f_best    = r.f_start;
    r.iters     = 0;
    r.converged = 0;

    tabu_ctx ctx = { f, n, cur, r.f_start, step, tabu_until, 0, r.f_best, worse };

    for (int it = 0; it < p->max_iter; it++) {
        ctx.iter = it;
        ctx.f_best = r.f_best;

        double fv;
        int m = best(&ctx, &fv);
        r.iters = it + 1;

        /* brak ruchu poprawiajacego (minimum lokalne dla biezacych krokow):
         * zmniejsz krok wspolrzednych, ktorych oba ruchy pogarszaja f */
        int stuck = m < 0 || fv >= ctx.f_cur;
        double step_hi = 0.0;
        for (int d = 0; d < n; d++) {
            if (stuck && worse[2 * d] && worse[2 * d + 1]) step[d] *= 0.5;
            if (step[d] > step_hi) step_hi = step[d];
        }

        if (m >= 0) {
            int d = m >> 1;
            cur[d] += (m & 1) ? step[d] : -step[d];
            tabu_until[m ^ 1] = it + 1 + p->tenure;
            if (fv < ctx.f_cur) step[d] = fmin(step[d] * 2.0, p->step_max);
            ctx.f_cur = fv;
            if (fv < r.f_best) {
                r.f_best = fv;
                memcpy(x, cur, sizeof(double) * n);
            }
        }

        /* kryterium Cauchy'ego: kazdy kolejny ruch ma norme < eps */
        if (step_hi < p->eps) { r.converged = 1; break; }
    }

    free(cur);
    free(step);
    free(tabu_until);
    free(worse);
    return r;
}
