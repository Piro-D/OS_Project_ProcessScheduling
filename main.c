#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

#include "processes/processes.h"
#include "scheduler/scheduler.h"

int main(void)
{
    printf("Parent process PID: %d\n", getpid());

    // Create CPU-bound process
    pid_t cpu_pid = create_process(prime_calculator);

    if (cpu_pid < 0)
        return 1;

    // Create I/O-bound process
    pid_t io_pid = create_process(data_entry);

    if (io_pid < 0)
    {
        waitpid(cpu_pid, NULL, 0);
        return 1;
    }

    printf("CPU-bound child PID: %d\n", cpu_pid);
    printf("IO-bound child PID: %d\n", io_pid);

    // Prevent conflicting terminal input
    waitpid(io_pid, NULL, 0);

    // Create mixed process
    pid_t mixed_pid = create_process(statistical_calculator);

    if (mixed_pid < 0)
    {
        waitpid(cpu_pid, NULL, 0);
        return 1;
    }

    printf("Mixed child PID: %d\n", mixed_pid);

    // Wait for remaining children
    waitpid(cpu_pid, NULL, 0);
    waitpid(mixed_pid, NULL, 0);

    printf("All child processes terminated.\n");

    return 0;
}