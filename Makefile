CC     = gcc
MPICC  = mpicc
NVCC   = nvcc

CFLAGS   = -std=gnu11 -O2 -Wall -Wextra -Icommon
NVCFLAGS = -O2 -Icommon
LDLIBS   = -lm

BIN    = bin
COMMON = common/tabu.c common/funcs.c common/check.c
HDRS   = $(wildcard common/*.h)

# Nazwy celow pokrywaja sie z nazwami katalogow, stad .PHONY.
.PHONY: seq omp proc mpi gpu clean report1 report2

seq:  $(BIN)/tabu_seq
omp:  $(BIN)/tabu_omp
proc: $(BIN)/tabu_proc
mpi:  $(BIN)/tabu_mpi
gpu:  $(BIN)/tabu_gpu

$(BIN)/tabu_seq: seq/main.c $(COMMON) $(HDRS) | $(BIN)
	$(CC) $(CFLAGS) -o $@ seq/main.c $(COMMON) $(LDLIBS)

$(BIN)/tabu_omp: omp/main.c $(COMMON) $(HDRS) | $(BIN)
	$(CC) $(CFLAGS) -fopenmp -o $@ omp/main.c $(COMMON) $(LDLIBS)

$(BIN)/tabu_proc: proc/main.c $(COMMON) $(HDRS) | $(BIN)
	$(CC) $(CFLAGS) -pthread -o $@ proc/main.c $(COMMON) $(LDLIBS)

$(BIN)/tabu_mpi: mpi/main.c $(COMMON) $(HDRS) | $(BIN)
	$(MPICC) $(CFLAGS) -o $@ mpi/main.c $(COMMON) $(LDLIBS)

$(BIN)/tabu_gpu: gpu/main.cu $(COMMON) $(HDRS) | $(BIN)
	$(NVCC) $(NVCFLAGS) -o $@ gpu/main.cu $(COMMON) $(LDLIBS)

$(BIN):
	mkdir -p $@

clean:
	rm -rf $(BIN)
	rm -f *.o */*.o

# --- Sprawozdania -----------------------------------------------------------
# make report1 / make report2 – wykresy + tabele z results/*.csv, potem PDF.
# Python musi miec matplotlib, np.: make report1 PY="uv run -q --with matplotlib python"
PY ?= python3
VERSIONS_report1 = omp proc
VERSIONS_report2 = mpi gpu

report1: DIR = report/etap1
report2: DIR = report/etap2
report1 report2:
	@mkdir -p $(DIR)/tabele $(DIR)/fig
	$(PY) scripts/table.py results/seq.csv $(DIR)/tabele
	@for v in $(VERSIONS_$@); do \
	  if [ -f results/$$v.csv ]; then \
	    $(PY) scripts/plot.py results/$$v.csv results/seq.csv && \
	    $(PY) scripts/table.py results/$${v}_summary.csv $(DIR)/tabele && \
	    cp results/$${v}_speedup_*.png $(DIR)/fig/; \
	  else echo "brak results/$$v.csv - pomijam $$v"; fi; \
	done
	@S=$$(for v in $(VERSIONS_$@); do [ -f results/$${v}_summary.csv ] && echo results/$${v}_summary.csv; done); \
	  if [ -n "$$S" ]; then $(PY) scripts/compare.py $(DIR)/fig $$S && mv $(DIR)/fig/porownanie.tex $(DIR)/tabele/; fi
	cd $(DIR) && for i in 1 2; do \
	  pdflatex -interaction=nonstopmode -halt-on-error sprawozdanie.tex > /dev/null \
	  || { tail -30 sprawozdanie.log; exit 1; }; done
	@echo "PDF: $(DIR)/sprawozdanie.pdf"
