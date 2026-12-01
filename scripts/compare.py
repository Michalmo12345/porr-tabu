#!/usr/bin/env python3
"""Porownanie wersji rownoleglych: S(n,p) dla najwiekszego n kazdej funkcji.

Uzycie: scripts/compare.py <katalog_wyjsciowy> results/omp_summary.csv results/proc_summary.csv ...
Tworzy: <katalog>/porownanie_<func>.png oraz <katalog>/porownanie.tex (tabela).
"""
import csv
import sys
from collections import defaultdict
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

NAMES = {"rosenbrock": "Ext. Rosenbrock", "woods": "Woods"}
LABELS = {"omp": "OpenMP", "proc": "procesy", "mpi": "MPI", "gpu": "GPU"}


def main():
    out = Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    data = defaultdict(dict)  # (func, n) -> version -> {p: (S, Tp)}
    versions = []
    t_seq = {}
    for src in map(Path, sys.argv[2:]):
        v = src.name.removesuffix("_summary.csv")
        versions.append(v)
        with src.open() as fh:
            for r in csv.DictReader(fh):
                key = (r["func"], int(r["n"]))
                data[key].setdefault(v, {})[int(r["threads"])] = (
                    float(r["speedup"]), float(r["T_par_s"]), r.get("szac") == "1")
                t_seq[key] = float(r["T_seq_s"])

    funcs = sorted({k[0] for k in data})
    rows = []
    for func in funcs:
        n = max(k[1] for k in data if k[0] == func)
        fig, ax = plt.subplots(figsize=(7, 5))
        ps = set()
        top = 1.0
        for v in versions:
            pts = sorted(data[(func, n)].get(v, {}).items())
            if not pts:
                continue
            ps.update(p for p, _ in pts)
            meas = [(p, s) for p, (s, _, e) in pts if not e]
            line, = ax.plot([p for p, _ in meas], [s for _, s in meas], marker="o",
                            label=LABELS.get(v, v))
            for p, (s, _, e) in pts:
                if e:
                    prev = max((q for q in meas if q[0] < p), default=None)
                    if prev:
                        ax.plot([prev[0], p], [prev[1], s], ls=":", color=line.get_color())
                    ax.plot([p], [s], marker="o", mfc="white", color=line.get_color(),
                            label=f"{LABELS.get(v, v)}, $p = {p}$ (szacunek)")
            top = max([top] + [s for _, (s, _, _) in pts])
        ticks = sorted(ps)
        ax.plot(ticks, ticks, "k--", lw=1, label="idealne ($S = p$)")
        ax.set_ylim(0, top * 1.25)
        ax.set_xscale("log", base=2)
        ax.set_xticks(ticks)
        ax.set_xticklabels([str(t) for t in ticks])
        ax.set_xlabel("liczba wątków / procesów $p$")
        ax.set_ylabel("przyspieszenie $S(n, p)$")
        ax.grid(True, alpha=0.3)
        ax.legend(fontsize=9)
        fig.tight_layout()
        fig.savefig(out / f"porownanie_{func}.png", dpi=150)
        plt.close(fig)
        for p in ticks:
            cells = []
            for v in versions:
                if p in data[(func, n)].get(v, {}):
                    s, tp, e = data[(func, n)][v][p]
                    m = r"$^{*}$" if e else ""
                    cells.append(f"{tp:.1f}{m} & {s:.2f}{m}")
                else:
                    cells.append(r"\multicolumn{2}{c}{--}")
            rows.append((func, n, p, cells))

    hdr = " & ".join(rf"\multicolumn{{2}}{{c}}{{{LABELS.get(v, v)}}}" for v in versions)
    sub = " & ".join(r"$T$ [s] & $S$" for _ in versions)
    cols = "llr" + "rr" * len(versions)
    lines = [rf"\begin{{tabular}}{{{cols}}}", r"\toprule",
             rf"funkcja & $T(n,1)$ [s] & $p$ & {hdr} \\",
             rf" & & & {sub} \\", r"\midrule"]
    prev = None
    for func, n, p, cells in rows:
        if prev and prev != func:
            lines.append(r"\midrule")
        first = prev != func
        lab = f"{NAMES.get(func, func)}, $n={n}$" if first else ""
        ts = f"{t_seq[(func, n)]:.1f}" if first else ""
        lines.append(f"{lab} & {ts} & {p} & " + " & ".join(cells) + r" \\")
        prev = func
    lines += [r"\bottomrule", r"\end{tabular}"]
    if any("^{*}" in c for *_, cells in rows for c in cells):
        lines.append(r"\\[2pt]{\footnotesize $^{*}$ szacunek, nie pomiar -- zob. opis w tekście}")
    lines.append("")
    (out / "porownanie.tex").write_text("\n".join(lines))
    print(out / "porownanie.tex")


if __name__ == "__main__":
    main()
