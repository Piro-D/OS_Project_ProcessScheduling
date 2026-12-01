#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "scheduler.h"

pid_t create_process(void (*workload)(void))
{
    fflush(stdout);

    pid_t pid = fork();

    if (pid < 0)
    {
        perror("Fork failed");
        return -1;
    }
    else if (pid == 0)
    {
        workload();
        exit(EXIT_SUCCESS);
    }

    return pid;
}