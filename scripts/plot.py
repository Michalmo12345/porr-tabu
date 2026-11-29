#!/usr/bin/env python3
"""Wykresy przyspieszen na podstawie results/*.csv.

Uzycie: scripts/plot.py [results/omp.csv] [results/seq.csv]

S(n, p) = T(n, 1) / T(n, p), gdzie T(n, 1) to czas wersji sekwencyjnej
(results/seq.csv). Dla kazdej (funkcja, n, p) brany jest minimalny czas
z powtorzen.
Tworzy: results/<wersja>_speedup_<func>.png, results/<wersja>_summary.csv
"""
import csv
import sys
from collections import defaultdict
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402


def load(path):
    best = defaultdict(lambda: float("inf"))
    version = None
    with path.open() as fh:
        for row in csv.DictReader(fh):
            version = row["version"]
            key = (row["func"], int(row["n"]), int(row["threads"]))
            best[key] = min(best[key], float(row["time_s"]))
    return version, best


def main():
    par_path = Path(sys.argv[1] if len(sys.argv) > 1 else "results/omp.csv")
    seq_path = Path(sys.argv[2] if len(sys.argv) > 2 else "results/seq.csv")
    version, par = load(par_path)
    _, seq = load(seq_path)

    out_dir = par_path.parent
    summary = out_dir / f"{version}_summary.csv"
    funcs = sorted({k[0] for k in par})
    with summary.open("w", newline="") as fh:
        w = csv.writer(fh)
        w.writerow(["func", "n", "threads", "T_seq_s", "T_par_s", "speedup", "efficiency"])
        for func in funcs:
            sizes = sorted({k[1] for k in par if k[0] == func})
            fig, ax = plt.subplots(figsize=(7, 5))
            all_threads = set()
            for n in sizes:
                t1 = seq[(func, n, 1)]
                threads = sorted(k[2] for k in par if k[0] == func and k[1] == n)
                all_threads.update(threads)
                sp = []
                for t in threads:
                    tp = par[(func, n, t)]
                    s = t1 / tp
                    sp.append(s)
                    w.writerow([func, n, t, f"{t1:.3f}", f"{tp:.3f}",
                                f"{s:.3f}", f"{s / t:.3f}"])
                ax.plot(threads, sp, marker="o", label=f"n = {n}")
            ticks = sorted(all_threads)
            ax.plot(ticks, ticks, "k--", lw=1, label="idealne")
            ax.set_xscale("log", base=2)
            ax.set_xticks(ticks)
            ax.set_xticklabels([str(t) for t in ticks])
            ax.set_xlabel("liczba watkow p")
            ax.set_ylabel("przyspieszenie S(n, p) = T(n, 1) / T(n, p)")
            ax.set_title(f"{version.upper()} – {func}")
            ax.grid(True, alpha=0.3)
            ax.legend()
            fig.tight_layout()
            png = out_dir / f"{version}_speedup_{func}.png"
            fig.savefig(png, dpi=150)
            plt.close(fig)
            print(png)
    print(summary)


if __name__ == "__main__":
    main()
