#!/usr/bin/env python3
"""Tabele LaTeX z przyspieszeniami na podstawie results/<wersja>_summary.csv.

Uzycie: scripts/table.py results/omp_summary.csv report/etap1/tabele
        scripts/table.py results/seq.csv report/etap1/tabele
Tworzy: <katalog>/<wersja>_<func>.tex - tabela T(n,p), S(n,p), E(n,p),
        lub dla seq.csv: <katalog>/seq_<func>.tex - iteracje, czas, f, ||x - x*||.
Wersja brana jest z nazwy pliku (omp_summary.csv -> omp).
"""
import csv
import sys
from collections import defaultdict
from pathlib import Path


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        sys.exit(1)
    src = Path(sys.argv[1])
    out_dir = Path(sys.argv[2])
    out_dir.mkdir(parents=True, exist_ok=True)
    if src.name == "seq.csv":
        seq_tables(src, out_dir)
        return
    version = src.name.removesuffix("_summary.csv")

    rows = defaultdict(list)
    with src.open() as fh:
        for r in csv.DictReader(fh):
            rows[r["func"]].append(r)

    for func, rs in sorted(rows.items()):
        rs.sort(key=lambda r: (int(r["n"]), int(r["threads"])))
        lines = [
            r"\begin{tabular}{rrrrrrr}",
            r"\toprule",
            r"$n$ & $T(n,1)$ [s] & $p$ & \multicolumn{2}{c}{$T(n,p)$ [s]} & $S(n,p)$ & $E(n,p)$ \\",
            r" & & & min. & maks. & & \\",
            r"\midrule",
        ]
        prev_n = None
        any_est = False
        for r in rs:
            n = r["n"]
            if prev_n is not None and n != prev_n:
                lines.append(r"\midrule")
            first = n != prev_n
            est = r.get("szac") == "1"
            any_est |= est
            mark = r"$^{*}$" if est else ""
            tmax = "--" if est else f"{float(r['T_par_max_s']):.2f}"
            n_cell = n if first else ""
            t1_cell = f"{float(r['T_seq_s']):.2f}" if first else ""
            lines.append(
                f"{n_cell} & {t1_cell} & {r['threads']} & "
                f"{float(r['T_par_s']):.2f}{mark} & {tmax} & "
                f"{float(r['speedup']):.2f}{mark} & {fmt_e(float(r['efficiency']))}{mark} \\\\"
            )
            prev_n = n
        lines += [r"\bottomrule", r"\end{tabular}"]
        if any_est:
            lines.append(r"\\[2pt]{\footnotesize $^{*}$ szacunek, nie pomiar -- zob. opis w tekście}")
        lines.append("")
        dst = out_dir / f"{version}_{func}.tex"
        dst.write_text("\n".join(lines))
        print(dst)


def fmt_e(e):
    return f"{e:.3f}" if e < 0.01 else f"{e:.2f}"


def sci(v):
    m, e = f"{v:.2e}".split("e")
    return rf"${m}\cdot10^{{{int(e)}}}$"


def seq_tables(src, out_dir):
    best = {}
    tmax = {}
    with src.open() as fh:
        for r in csv.DictReader(fh):
            key = (r["func"], int(r["n"]))
            tmax[key] = max(tmax.get(key, 0.0), float(r["time_s"]))
            if key not in best or float(r["time_s"]) < float(best[key]["time_s"]):
                best[key] = r
    for func in sorted({k[0] for k in best}):
        lines = [
            r"\begin{tabular}{rrrrrrc}",
            r"\toprule",
            r"$n$ & iteracje & \multicolumn{2}{c}{$T(n,1)$ [s]} & $f(x_{best})$ & $\|x_{best} - x^*\|_2$ & zbieżność \\",
            r" & & min. & maks. & & & \\",
            r"\midrule",
        ]
        for (fn, n), r in sorted(best.items()):
            if fn != func:
                continue
            lines.append(
                f"{n} & {int(r['iters'])} & {float(r['time_s']):.2f} & {tmax[(fn, n)]:.2f} & "
                f"{sci(float(r['f_best']))} & {sci(float(r['dist_opt']))} & "
                f"{'tak' if r['converged'] == '1' else 'nie'} \\\\"
            )
        lines += [r"\bottomrule", r"\end{tabular}", ""]
        dst = out_dir / f"seq_{func}.tex"
        dst.write_text("\n".join(lines))
        print(dst)


if __name__ == "__main__":
    main()
