# AGENTS.md – zasady projektu porr-tabu

Plik dla ludzi i asystentów AI (Claude Code, Codex, Cursor itp.). Czytać przed każdą zmianą.
`CLAUDE.md` tylko importuje ten plik – zmiany wprowadzać **tutaj**.

## Projekt

PORR, semestr zimowy 2026/2027, prowadzący Andrzej Karbowski.
**Zadanie 15: Tabu Search** na dwóch funkcjach z Dodatku do instrukcji:

- **Extended Rosenbrock** (funkcja nr 4), n parzyste, x⁽⁰⁾ = (−1.2, 1.0, …)
- **Woods** (funkcja nr 2), n podzielne przez 4, x⁽⁰⁾ = (−3, −1, −3, −1, …)

Obie mają minimum x* = (1, …, 1), f* = 0. Nie zmieniać funkcji ani punktów startowych.

| Etap | Termin | Wersje |
|---|---|---|
| I | **8 XII 2026** | sekwencyjna, OpenMP (`omp/`), procesy fork + pamięć współdzielona (`proc/`) |
| II | **12 I 2027** | MPI (`mpi/`), GPU CUDA (`gpu/`) |

Spóźnienie: −2 pkt za każdy tydzień (każdy etap to max 20 pkt).

## Wymagania z instrukcji (obowiązkowe)

1. **C, bez obiektów** – kod proceduralny, prosty interfejs.
2. **Wszystkie wersje równoległe pochodzą od tej samej wersji sekwencyjnej** (patrz Architektura).
3. **Kryterium zbieżności Cauchy'ego** – stop, gdy ‖x(k+1) − x(k)‖ < eps. Jest zaimplementowane w `tabu_run()`.
4. **Sprawdzanie poprawności** każdego wyniku (ponowne obliczenie f i ‖x − x*‖₂), **poza pomiarem czasu**.
5. **Rozmiary zadań**: największe n tak, by wersja sekwencyjna liczyła ok. **2 minut**; kilka n i kilka liczb wątków/procesów.
6. **Przyspieszenie** S(n, p) = T(n, 1) / T(n, p), gdzie **T(n, 1) to czas `tabu_seq`** (nie wersji równoległej na 1 wątku).
   W sprawozdaniu jest tabela i wykres w funkcji p, z osobną krzywą dla każdego n.
7. Po każdym etapie: **sprawozdanie (PDF) + kody źródłowe** mailem do prowadzącego.

## Architektura

```
common/funcs.c   rosenbrock(), woods(), func_by_name()
common/tabu.c    tabu_run()       – pętla główna (wspólna dla wszystkich wersji)
                 tabu_best_seq()  – sekwencyjne szukanie najlepszego sąsiada
                 tabu_eval_move(), tabu_admissible() – używać w wersjach równoległych
common/check.c   check_result(), check_dist_to_opt()
common/timer.h   timer_now()
<wersja>/main.c  program; podaje tabu_run() własną funkcję tabu_best_fn
```

**Wersja równoległa zmienia tylko `tabu_best_fn`**, czyli przeszukanie 2n sąsiadów i wybór najlepszego
dopuszczalnego ruchu (argmin). Nie kopiować i nie modyfikować pętli głównej w swojej wersji.
Jeśli coś w `common/` trzeba zmienić, to zmiana dotyczy wszystkich – uzgodnić ją z zespołem i potem
powtórzyć pomiary `seq`.

Kontrakt `tabu_best_fn(ctx, &f_out)`:
- dla każdego ruchu m ∈ [0, 2n) policzyć `v = tabu_eval_move(ctx, buf, m)` na **prywatnej kopii** `buf` punktu
  `ctx->x` (funkcja ustawia też `ctx->worse[m]`, który trzeba zebrać do procesu głównego),
- spośród ruchów z `tabu_admissible(ctx, m, v)` zwrócić ten o najmniejszym `v`;
  **przy remisie mniejszy `m`** – wtedy wynik jest bitowo identyczny z sekwencyjnym,
- zwrócić `-1`, gdy żaden ruch nie jest dopuszczalny.

Wzorcowa implementacja: `omp/main.c` (redukcja `argmin` + `--verify` porównujące z seq).

## Interfejs programów (jednolity)

```
bin/tabu_<wersja> <rosenbrock|woods> <n> [max_iter] [--verify]
```

Liczbę wątków lub procesów ustawia się standardowo dla danego narzędzia (`OMP_NUM_THREADS`,
`mpirun -np`, argument itp.); opisać to w nagłówku `main.c`.
Program wypisuje **jedną linię CSV** na stdout:

```
version,func,n,threads,iters,converged,time_s,f_start,f_best,dist_opt,ok
```

- `version` = nazwa katalogu (`seq`, `omp`, `proc`, `mpi`, `gpu`), `threads` = p (wątki/procesy),
- `time_s` = czas samego `tabu_run()` (bez alokacji danych wejściowych i bez sprawdzania),
- `ok` = 1, gdy `check_result()` przeszło; kod wyjścia 0 tylko przy `ok=1`.

Każda wersja musi dla tych samych (func, n) dawać **ten sam `iters` i `f_best`** co `seq`.

## Pomiary

- Skrypt: `scripts/run.sh <wersja>` zapisuje `results/<wersja>.csv`. Nową wersję dodać jako funkcję `run_<wersja>`
  w tym samym skrypcie, z **tymi samymi n** (`SIZES_ROSENBROCK`, `SIZES_WOODS`) i tym samym `REPS`.
- p ∈ {1, 2, 4, 8, 16} (lub tyle, ile jest dostępne – opisać w sprawozdaniu).
- Do obliczeń brany jest **minimalny** czas z powtórzeń.
- `seq` i wersję równoległą mierzyć **na tej samej maszynie** i bez innego obciążenia
  (laptop na zasilaczu, zamknięte ciężkie programy).
- `results/` jest w `.gitignore`. Do repo trafiają wygenerowane tabele i wykresy w `report/etapN/`.

## Sprawozdania

LaTeX, wspólny wygląd dla obu etapów:

```
report/preamble.tex         wspólna preambuła + dane zespołu (\zespol) – nie zmieniać per etap
report/tytul.tex            strona tytułowa
report/szablon_wersji.tex   SZABLON sekcji jednej wersji równoległej
report/etapN/sprawozdanie.tex  plik główny (tylko \input sekcji)
report/etapN/sekcje/*.tex   jedna sekcja = jeden plik = jeden autor
report/etapN/tabele, fig    GENEROWANE przez make – nie edytować ręcznie
```

- Każdy edytuje **tylko swój** `sekcje/<wersja>.tex`, kopiując strukturę z `report/szablon_wersji.tex`:
  *Sposób zrównoleglenia → Implementacja (kluczowy fragment kodu) → Wyniki (tabela + wykres dla każdej funkcji) → Wnioski*.
  Wzór wypełnionej sekcji: `report/etap1/sekcje/omp.tex`.
- Tabele i wykresy wstawiać makrami `\tabelaS{...}` i `\wykres{...}` z preambuły (nie własnymi).
- Budowanie: `make report1` / `make report2` (generuje wykresy i tabele z `results/*.csv`, potem PDF).
  Python z matplotlib, np. `make report1 PY="uv run -q --with matplotlib python"`.
- Wykresy: oś X – p (log₂), oś Y – S(n, p), linia przerywana = przyspieszenie idealne, jedna krzywa na każde n.
- Oddanie: `report/etapN/sprawozdanie.pdf` + archiwum kodów (`git archive -o porr-tabu-etapN.zip HEAD`).

## Git

- Nie commitować bezpośrednio na `main` – osobna gałąź na każdą wersję (`omp`, `proc`, `mpi`, `gpu`) i PR.
- Nie commitować `bin/`, `results/*.csv`, plików pomocniczych LaTeX-a ani PDF.
- Język: komentarze w kodzie po polsku bez ogonków (jak w `common/`), sprawozdania po polsku z ogonkami.
