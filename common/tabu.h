#ifndef TABU_H
#define TABU_H

/* Algorytm Tabu Search (minimalizacja ciagla).
 *
 * Sasiedztwo punktu x: 2n ruchow, ruch m zmienia wspolrzedna d = m/2
 * o -step[d] (m parzyste) lub +step[d] (m nieparzyste).
 * W kazdej iteracji wykonywany jest najlepszy dopuszczalny ruch (nawet jesli
 * pogarsza f – to pozwala wychodzic z minimow lokalnych).
 * Po wykonaniu ruchu m ruch odwrotny (m^1) jest tabu przez `tenure` iteracji.
 * Kryterium aspiracji: ruch tabu dozwolony, jesli daje wynik lepszy od
 * dotychczas najlepszego.
 *
 * Krok adaptacyjny dla kazdej wspolrzednej: gdy zaden ruch nie poprawia f,
 * kroki wspolrzednych d, ktorych oba ruchy
 * pogarszaja f, maleja 2x; gdy wykonany ruch na d poprawil f,
 * step[d] rosnie 2x (do step_max).
 *
 * Kryterium zbieznosci Cauchy'ego: ruch zmienia jedna wspolrzedna o step[d],
 * wiec ||x(k+1) - x(k)|| <= max_d step[d]. Algorytm konczy sie, gdy
 * max_d step[d] < eps. `max_iter` to tylko zabezpieczenie.
 *
 * Petla glowna jest wspolna; wersje rownolegle podmieniaja tylko funkcje
 * wyszukujaca najlepszego sasiada (tabu_best_fn).
 */

#include "funcs.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int    n;          /* wymiar */
    int    max_iter;   /* maksymalna liczba iteracji (zabezpieczenie) */
    int    tenure;     /* dlugosc kadencji tabu */
    double step0;      /* krok poczatkowy */
    double step_max;   /* maksymalny krok */
    double eps;        /* kryterium Cauchy'ego: stop gdy ||x(k+1)-x(k)|| < eps */
} tabu_params;

/* Stan widoczny dla funkcji szukajacej najlepszego sasiada. */
typedef struct {
    func_t         f;
    int            n;
    const double  *x;          /* biezacy punkt */
    double         f_cur;      /* f(x) */
    const double  *step;       /* [n] krok dla kazdej wspolrzednej */
    const int     *tabu_until; /* [2n]: ruch m tabu, gdy iter < tabu_until[m] */
    int            iter;
    double         f_best;     /* do kryterium aspiracji */
    unsigned char *worse;      /* [2n] wyjscie: 1 gdy ruch m nie poprawia f_cur */
} tabu_ctx;

/* Szuka najlepszego dopuszczalnego ruchu; zwraca jego indeks (lub -1)
 * oraz wartosc funkcji w *f_out. Wypelnia ctx->worse. */
typedef int (*tabu_best_fn)(const tabu_ctx *ctx, double *f_out);

typedef struct {
    double f_start;
    double f_best;
    int    iters;
    int    converged;  /* 1 gdy spelnione kryterium Cauchy'ego */
} tabu_result;

/* Domyslne parametry dla wymiaru n. */
tabu_params tabu_default_params(int n);

/* Punkt startowy z Dodatku: Rosenbrock (-1.2, 1, ...), Woods (-3, -1, -3, -1, ...). */
void tabu_start_point(const char *func, double *x, int n);

/* Wartosc f po wykonaniu ruchu m; buf to kopia x (przywracana po obliczeniu).
 * Zapisuje tez ctx->worse[m]. */
double tabu_eval_move(const tabu_ctx *ctx, double *buf, int m);

/* Czy ruch o wartosci fval jest dopuszczalny (nie tabu lub aspiracja). */
int tabu_admissible(const tabu_ctx *ctx, int m, double fval);

/* Sekwencyjne szukanie najlepszego sasiada. */
int tabu_best_seq(const tabu_ctx *ctx, double *f_out);

/* Uruchamia Tabu Search. x: punkt startowy na wejsciu,
 * najlepszy znaleziony punkt na wyjsciu. */
tabu_result tabu_run(func_t f, const tabu_params *p, double *x, tabu_best_fn best);

#ifdef __cplusplus
}
#endif

#endif /* TABU_H */
