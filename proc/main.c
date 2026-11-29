/* Wersja wieloprocesowa: fork + pamiec wspoldzielona. */
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "check.h"
#include "funcs.h"
#include "tabu.h"
#include "timer.h"

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    /* TODO */
    return 0;
}
