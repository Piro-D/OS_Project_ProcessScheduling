
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include "processes/processes.h"
#include "scheduler/scheduler.h"

int main(void)
{
    printf("Parent process PID: %d\n", getpid());

    // Create CPU-bound processes
    pid_t prime_pid = create_process(prime_calculator);
    pid_t matrix_pid = create_process(matrix_calculator);

    // Create I/O-bound process
    pid_t data_pid = create_process(data_entry);

    // Wait to prevent conflicting terminal input
    if (data_pid > 0)
        waitpid(data_pid, NULL, 0);

    // Create second I/O-bound process
    pid_t inventory_pid = create_process(inventory_management);

    if (inventory_pid > 0)
        waitpid(inventory_pid, NULL, 0);

    // Create mixed process
    pid_t stats_pid = create_process(statistical_calculator);

    // Wait for remaining child processes
    if (prime_pid > 0)
        waitpid(prime_pid, NULL, 0);

    if (matrix_pid > 0)
        waitpid(matrix_pid, NULL, 0);

    if (stats_pid > 0)
        waitpid(stats_pid, NULL, 0);

    printf("\nAll child processes terminated.\n");

    if (prime_pid < 0 || matrix_pid < 0 ||
        data_pid < 0 || inventory_pid < 0 ||
        stats_pid < 0)
    {
        return 1;
    }

    return 0;
}
