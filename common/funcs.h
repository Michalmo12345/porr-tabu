#ifndef FUNCS_H
#define FUNCS_H

/* Funkcje testowe (Rosenbrock, Woods). */

#ifdef __cplusplus
extern "C" {
#endif

typedef double (*func_t)(const double *x, int n);

/* Extended Rosenbrock (Dodatek, funkcja 4), n parzyste.
 * Minimum: x = (1,...,1), f = 0. */
double rosenbrock(const double *x, int n);

/* Woods (Dodatek, funkcja 2), n podzielne przez 4.
 * Minimum: x = (1,...,1), f = 0. */
double woods(const double *x, int n);

/* Zwraca funkcje po nazwie ("rosenbrock" / "woods") lub NULL. */
func_t func_by_name(const char *name);

#ifdef __cplusplus
}
#endif

#endif /* FUNCS_H */
