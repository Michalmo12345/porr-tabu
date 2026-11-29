#include "funcs.h"

#include <math.h>
#include <string.h>

double rosenbrock(const double *x, int n)
{
    double s = 0.0;
    for (int i = 0; i + 1 < n; i += 2) {
        double a = x[i + 1] - x[i] * x[i];
        double b = 1.0 - x[i];
        s += 100.0 * a * a + b * b;
    }
    return s;
}

double woods(const double *x, int n)
{
    double s = 0.0;
    for (int i = 0; i + 3 < n; i += 4) {
        double x1 = x[i], x2 = x[i + 1], x3 = x[i + 2], x4 = x[i + 3];
        double a = x2 - x1 * x1;
        double b = x4 - x3 * x3;
        s += 100.0 * a * a + (1.0 - x1) * (1.0 - x1)
           + 90.0 * b * b + (1.0 - x3) * (1.0 - x3)
           + 10.0 * (x2 + x4 - 2.0) * (x2 + x4 - 2.0)
           + 0.1 * (x2 - x4) * (x2 - x4);
    }
    return s;
}

func_t func_by_name(const char *name)
{
    if (strcmp(name, "rosenbrock") == 0) return rosenbrock;
    if (strcmp(name, "woods") == 0) return woods;
    return NULL;
}
