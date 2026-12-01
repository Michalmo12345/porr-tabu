#!/usr/bin/env python3
"""Wykresy przyspieszen na podstawie results/*.csv.

Uzycie: scripts/plot.py [results/omp.csv] [results/seq.csv]

S(n, p) = T(n, 1) / T(n, p), gdzie T(n, 1) to czas wersji sekwencyjnej
(results/seq.csv). Dla kazdej (funkcja, n, p) brany jest minimalny czas
z powtorzen; w podsumowaniu zapisywany jest tez czas maksymalny (rozrzut).

Jesli istnieje results/<wersja>_szacunek.csv (ten sam format), jego wiersze
uzupelniaja brakujace punkty i sa oznaczane jako szacunek (kolumna szac=1,
pusty znacznik na wykresie).

Tworzy: results/<wersja>_speedup_<func>.png, results/<wersja>_summary.csv
"""
import csv
import sys
from collections import defaultdict
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

AXIS = {"omp": "liczba wątków $p$", "proc": "liczba procesów $p$",
        "mpi": "liczba procesów $p$", "gpu": "liczba wątków $p$"}


def load(path):
    t_min = defaultdict(lambda: float("inf"))
    t_max = defaultdict(float)
    version = None
    if not path.exists():
        return version, {}, {}
    with path.open() as fh:
        for row in csv.DictReader(fh):
            version = row["version"]
            key = (row["func"], int(row["n"]), int(row["threads"]))
            t = float(row["time_s"])
            t_min[key] = min(t_min[key], t)
            t_max[key] = max(t_max[key], t)
    return version, dict(t_min), dict(t_max)


def main():
    par_path = Path(sys.argv[1] if len(sys.argv) > 1 else "results/omp.csv")
    seq_path = Path(sys.argv[2] if len(sys.argv) > 2 else "results/seq.csv")
    version, par, par_max = load(par_path)
    _, seq, _ = load(seq_path)
    _, est, _ = load(par_path.with_name(f"{version}_szacunek.csv"))
    est = {k: v for k, v in est.items() if k not in par}
    for k, v in est.items():
        par[k] = par_max[k] = v

    out_dir = par_path.parent
    summary = out_dir / f"{version}_summary.csv"
    funcs = sorted({k[0] for k in par})
    with summary.open("w", newline="") as fh:
        w = csv.writer(fh)
        w.writerow(["func", "n", "threads", "T_seq_s", "T_par_s", "T_par_max_s",
                    "speedup", "efficiency", "szac"])
        for func in funcs:
            sizes = sorted({k[1] for k in par if k[0] == func})
            fig, ax = plt.subplots(figsize=(7, 4.6))
            all_threads, top = set(), 1.0
            for n in sizes:
                t1 = seq[(func, n, 1)]
                threads = sorted(k[2] for k in par if k[0] == func and k[1] == n)
                all_threads.update(threads)
                sp = []
                for t in threads:
                    key = (func, n, t)
                    s = t1 / par[key]
                    sp.append(s)
                    w.writerow([func, n, t, f"{t1:.3f}", f"{par[key]:.3f}",
                                f"{par_max[key]:.3f}", f"{s:.3f}", f"{s / t:.3f}",
                                int(key in est)])
                top = max(top, max(sp))
                meas = [(t, s) for t, s in zip(threads, sp) if (func, n, t) not in est]
                line, = ax.plot([t for t, _ in meas], [s for _, s in meas],
                                marker="o", label=f"$n = {n}$")
                for t, s in zip(threads, sp):
                    if (func, n, t) in est:
                        prev = max((pt for pt in meas if pt[0] < t), default=None)
                        if prev:
                            ax.plot([prev[0], t], [prev[1], s], ls=":", color=line.get_color())
                        ax.plot([t], [s], marker="o", mfc="white", color=line.get_color(),
                                label=f"$n = {n}$, $p = {t}$ (szacunek)")
            ticks = sorted(all_threads)
            ylim = top * 1.25
            ax.plot(ticks, ticks, "k--", lw=1, label="idealne ($S = p$)")
            ax.set_ylim(0, ylim)
            ax.set_xscale("log", base=2)
            ax.set_xticks(ticks)
            ax.set_xticklabels([str(t) for t in ticks])
            ax.set_xlabel(AXIS.get(version, "$p$"))
            ax.set_ylabel("przyspieszenie $S(n, p)$")
            ax.grid(True, alpha=0.3)
            ax.legend(fontsize=9)
            fig.tight_layout()
            png = out_dir / f"{version}_speedup_{func}.png"
            fig.savefig(png, dpi=150)
            plt.close(fig)
            print(png)
    print(summary)


if __name__ == "__main__":
    main()
