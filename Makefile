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
.PHONY: seq omp proc mpi gpu clean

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
