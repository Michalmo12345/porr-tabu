#include "check.h"

#include <math.h>
#include <stdio.h>

#include "funcs.h"

double check_dist_to_opt(const double *x, int n)
{
    double s = 0.0;
    for (int i = 0; i < n; i++)
        s += (x[i] - 1.0) * (x[i] - 1.0);
    return sqrt(s);
}

int check_result(const char *func, const double *x, int n,
                 double f_reported, double f_start)
{
    func_t f = func_by_name(func);
    if (!f) {
        fprintf(stderr, "check: nieznana funkcja %s\n", func);
        return 0;
    }
    double f_re = f(x, n);
    double tol = 1e-9 * fmax(1.0, fabs(f_re));
    if (fabs(f_re - f_reported) > tol) {
        fprintf(stderr, "check: f niezgodne (%.12g vs %.12g)\n", f_reported, f_re);
        return 0;
    }
    if (f_reported > f_start) {
        fprintf(stderr, "check: wynik gorszy od startu\n");
        return 0;
    }
    double dist = check_dist_to_opt(x, n);
    if (dist >= CHECK_DIST_TOL) {
        fprintf(stderr, "check: ||x - x*|| = %.3g >= %.0e\n", dist, CHECK_DIST_TOL);
        return 0;
    }
    return 1;
}
