#!/usr/bin/env python3
"""Tabele LaTeX z przyspieszeniami na podstawie results/<wersja>_summary.csv.

Uzycie: scripts/table.py results/omp_summary.csv report/etap1/tabele
        scripts/table.py results/seq.csv report/etap1/tabele
Tworzy: <katalog>/<wersja>_<func>.tex – tabela T(n,p), S(n,p), E(n,p),
        lub dla seq.csv: <katalog>/seq_<func>.tex – iteracje, czas, f, ||x - x*||.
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
            r"\begin{tabular}{rrrrrr}",
            r"\toprule",
            r"$n$ & $p$ & $T(n,1)$ [s] & $T(n,p)$ [s] & $S(n,p)$ & $E(n,p)$ \\",
            r"\midrule",
        ]
        prev_n = None
        for r in rs:
            n = r["n"]
            if prev_n is not None and n != prev_n:
                lines.append(r"\midrule")
            first = n != prev_n
            lines.append(
                f"{n if first else ''} & {r['threads']} & "
                f"{float(r['T_seq_s']):.2f} & {float(r['T_par_s']):.2f} & "
                f"{float(r['speedup']):.2f} & {float(r['efficiency']):.2f} \\\\"
            )
            prev_n = n
        lines += [r"\bottomrule", r"\end{tabular}", ""]
        dst = out_dir / f"{version}_{func}.tex"
        dst.write_text("\n".join(lines))
        print(dst)


def seq_tables(src, out_dir):
    best = {}
    with src.open() as fh:
        for r in csv.DictReader(fh):
            key = (r["func"], int(r["n"]))
            if key not in best or float(r["time_s"]) < float(best[key]["time_s"]):
                best[key] = r
    for func in sorted({k[0] for k in best}):
        lines = [
            r"\begin{tabular}{rrrrrc}",
            r"\toprule",
            r"$n$ & iteracje & $T(n,1)$ [s] & $f(x)$ & $\|x - x^*\|_2$ & zbieżność \\",
            r"\midrule",
        ]
        for (fn, n), r in sorted(best.items()):
            if fn != func:
                continue
            lines.append(
                f"{n} & {int(r['iters'])} & {float(r['time_s']):.2f} & "
                f"{float(r['f_best']):.2e} & {float(r['dist_opt']):.2e} & "
                f"{'tak' if r['converged'] == '1' else 'nie'} \\\\"
            )
        lines += [r"\bottomrule", r"\end{tabular}", ""]
        dst = out_dir / f"seq_{func}.tex"
        dst.write_text("\n".join(lines))
        print(dst)


if __name__ == "__main__":
    main()
