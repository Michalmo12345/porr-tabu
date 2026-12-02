/* Wersja wieloprocesowa: fork + pamiec wspoldzielona.
 *
 * Przed startem algorytmu tworzona jest pula p procesow: proces glowny
 * (wykonawca 0) i p-1 procesow potomnych (fork). Dane biezacej iteracji
 * (x, kroki, lista tabu) sa kopiowane do pamieci wspoldzielonej (mmap
 * MAP_SHARED), kazdy wykonawca przeszukuje swoj przedzial ruchow i zapisuje
 * lokalne minimum, a proces glowny wybiera zwyciezce.
 *
 * Synchronizacja: bariera na licznikach atomowych w pamieci wspoldzielonej
 * (aktywne czekanie z sched_yield). Iteracji jest bardzo duzo, a kazda
 * trwa krotko, wiec semafory (usypianie i budzenie procesow) byly ok. 10x
 * wolniejsze od wersji sekwencyjnej.
 * Remisy rozstrzygane sa na korzysc mniejszego indeksu ruchu, wiec wynik
 * jest identyczny z wersja sekwencyjna.
 *
 * Uzycie: tabu_proc <rosenbrock|woods> <n> [max_iter] [--verify]
 * Liczba procesow: zmienna PROC_NUM (domyslnie liczba rdzeni).
 * Wyjscie (CSV): version,func,n,threads,iters,converged,time_s,f_start,f_best,dist_opt,ok
 */
#include <math.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "check.h"
#include "funcs.h"
#include "tabu.h"
#include "timer.h"

/* Wynik jednego wykonawcy. */
typedef struct {
    double v;
    int    m;
} local_best;

/* Naglowek pamieci wspoldzielonej. */
typedef struct {
    int    gen;       /* numer zleconej iteracji (zmiana = start) */
    int    ndone;     /* ilu potomnych skonczylo biezaca iteracje */
    int    quit;      /* 1 = procesy potomne maja sie zakonczyc */
    int    iter;
    double f_cur;
    double f_best;
} shm_hdr;

/* Pula procesow; wskazniki do pamieci wspoldzielonej (te same adresy
 * we wszystkich procesach, bo mmap jest wykonany przed fork). */
static struct {
    int         p;
    int         n;
    func_t      f;
    pid_t      *pids;        /* [p] (prywatne procesu glownego) */
    shm_hdr    *hdr;
    local_best *res;         /* [p] */
    double     *x;           /* [n] */
    double     *step;        /* [n] */
    int        *tabu_until;  /* [2n] */
    unsigned char *worse;    /* [2n] */
} P;

static void *shm_alloc(size_t size)
{
    void *a = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (a == MAP_FAILED) { perror("mmap"); exit(1); }
    return a;
}

/* Aktywne czekanie; po dluzszym czasie oddaje procesor (gdy p > liczby rdzeni). */
static void spin_wait(unsigned *spins)
{
    if (++*spins > 1000) sched_yield();
}

/* Przeszukuje ruchy wykonawcy k i zapisuje lokalne minimum do P.res[k]. */
static void search_part(int k, double *buf)
{
    int n = P.n;
    tabu_ctx ctx = { P.f, n, P.x, P.hdr->f_cur, P.step, P.tabu_until,
                     P.hdr->iter, P.hdr->f_best, P.worse };
    int lo = (int)((long)2 * n * k / P.p);
    int hi = (int)((long)2 * n * (k + 1) / P.p);

    memcpy(buf, P.x, sizeof(double) * n);
    local_best b = { INFINITY, -1 };
    for (int m = lo; m < hi; m++) {
        double v = tabu_eval_move(&ctx, buf, m);
        if (tabu_admissible(&ctx, m, v) && v < b.v) {
            b.v = v;
            b.m = m;
        }
    }
    P.res[k] = b;
}

/* Petla procesu potomnego. */
static void worker_loop(int k)
{
    double *buf = malloc(sizeof(double) * P.n);
    int gen = 0;
    for (;;) {
        unsigned spins = 0;
        while (__atomic_load_n(&P.hdr->gen, __ATOMIC_ACQUIRE) == gen)
            spin_wait(&spins);
        gen++;
        if (P.hdr->quit) break;
        search_part(k, buf);
        __atomic_fetch_add(&P.hdr->ndone, 1, __ATOMIC_RELEASE);
    }
    free(buf);
    _exit(0);  /* bez exit(): nie oprozniac buforow stdio skopiowanych od rodzica */
}

static void pool_start(func_t f, int n, int p)
{
    P.p = p;
    P.n = n;
    P.f = f;
    P.hdr        = shm_alloc(sizeof(shm_hdr));
    P.res        = shm_alloc(sizeof(local_best) * p);
    P.x          = shm_alloc(sizeof(double) * n);
    P.step       = shm_alloc(sizeof(double) * n);
    P.tabu_until = shm_alloc(sizeof(int) * 2 * (size_t)n);
    P.worse      = shm_alloc(2 * (size_t)n);

    /* mmap zwraca pamiec wyzerowana: gen = ndone = quit = 0 */

    P.pids = malloc(sizeof(pid_t) * p);
    fflush(NULL);
    for (int k = 1; k < p; k++) {
        pid_t pid = fork();
        if (pid < 0) { perror("fork"); exit(1); }
        if (pid == 0) worker_loop(k);  /* nie wraca */
        P.pids[k] = pid;
    }
}

static void pool_stop(void)
{
    P.hdr->quit = 1;
    __atomic_fetch_add(&P.hdr->gen, 1, __ATOMIC_RELEASE);
    for (int k = 1; k < P.p; k++) waitpid(P.pids[k], NULL, 0);
    free(P.pids);
}

static int tabu_best_proc(const tabu_ctx *ctx, double *f_out)
{
    int n = ctx->n;

    /* stan iteracji do pamieci wspoldzielonej */
    memcpy(P.x, ctx->x, sizeof(double) * n);
    memcpy(P.step, ctx->step, sizeof(double) * n);
    memcpy(P.tabu_until, ctx->tabu_until, sizeof(int) * 2 * (size_t)n);
    P.hdr->iter   = ctx->iter;
    P.hdr->f_cur  = ctx->f_cur;
    P.hdr->f_best = ctx->f_best;

    /* start: zapisy powyzej beda widoczne dla potomnych po odczycie gen */
    P.hdr->ndone = 0;
    __atomic_fetch_add(&P.hdr->gen, 1, __ATOMIC_RELEASE);

    /* proces glowny liczy przedzial 0 */
    static double *buf = NULL;
    if (!buf) buf = malloc(sizeof(double) * n);
    search_part(0, buf);

    unsigned spins = 0;
    while (__atomic_load_n(&P.hdr->ndone, __ATOMIC_ACQUIRE) < P.p - 1)
        spin_wait(&spins);

    /* argmin po wykonawcach; przedzialy sa rosnace, wiec przy remisie
     * (porownanie ostre) wygrywa mniejszy indeks ruchu */
    local_best best = { INFINITY, -1 };
    for (int k = 0; k < P.p; k++)
        if (P.res[k].m >= 0 && P.res[k].v < best.v) best = P.res[k];

    memcpy(ctx->worse, P.worse, 2 * (size_t)n);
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

    const char *env = getenv("PROC_NUM");
    int nproc = env ? atoi(env) : (int)sysconf(_SC_NPROCESSORS_ONLN);
    if (nproc < 1) nproc = 1;
    if (nproc > 2 * n) nproc = 2 * n;

    double *x = malloc(sizeof(double) * n);
    tabu_start_point(fname, x, n);

    /* tworzenie puli poza pomiarem czasu (czas = sam tabu_run) */
    pool_start(f, n, nproc);

    double t0 = timer_now();
    tabu_result r = tabu_run(f, &p, x, tabu_best_proc);
    double t = timer_now() - t0;

    pool_stop();

    int ok = check_result(fname, x, n, r.f_best, r.f_start);

    if (verify) {
        /* porownanie z wersja sekwencyjna - wynik musi byc identyczny */
        double *xs = malloc(sizeof(double) * n);
        tabu_start_point(fname, xs, n);
        tabu_result rs = tabu_run(f, &p, xs, tabu_best_seq);
        int same = rs.f_best == r.f_best && rs.iters == r.iters
                   && memcmp(xs, x, sizeof(double) * n) == 0;
        fprintf(stderr, "verify: seq f=%.12g proc f=%.12g -> %s\n",
                rs.f_best, r.f_best, same ? "ZGODNE" : "ROZNE");
        ok = ok && same;
        free(xs);
    }

    printf("proc,%s,%d,%d,%d,%d,%.6f,%.10g,%.10g,%.6g,%d\n",
           fname, n, nproc, r.iters, r.converged, t,
           r.f_start, r.f_best, check_dist_to_opt(x, n), ok);

    free(x);
    return ok ? 0 : 2;
}
