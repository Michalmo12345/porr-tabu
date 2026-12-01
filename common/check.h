#ifndef CHECK_H
#define CHECK_H

/* Sprawdzanie poprawnosci wyniku. */

#ifdef __cplusplus
extern "C" {
#endif

/* Odleglosc euklidesowa od optimum (1,...,1). */
double check_dist_to_opt(const double *x, int n);

/* Maksymalna dopuszczalna odleglosc od optimum (1,...,1). */
#define CHECK_DIST_TOL 1e-4

/* Sprawdza, czy podana wartosc f zgadza sie z ponownym obliczeniem
 * (tolerancja 1e-9 * max(1, |f|)), czy wynik nie jest gorszy od punktu
 * startowego i czy ||x - x*|| < CHECK_DIST_TOL. Zwraca 1 gdy OK. */
int check_result(const char *func, const double *x, int n,
                 double f_reported, double f_start);

#ifdef __cplusplus
}
#endif

#endif /* CHECK_H */
