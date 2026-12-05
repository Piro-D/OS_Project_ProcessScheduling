#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <errno.h>
#include "processes/processes.h"
#include "scheduler/scheduler.h"

#define PROCESS_COUNT 5

int main(void)
{
    printf("Parent process PID: %d\n", getpid());


    PCB processes[PROCESS_COUNT];

    initialize_process(
        &processes[0],
        "Prime Calculator",
        CPU_BOUND,
        2,
        prime_calculator
    );

    initialize_process(
        &processes[1],
        "Matrix Calculator",
        CPU_BOUND,
        2,
        matrix_calculator
    );

    initialize_process(
        &processes[2],
        "Data Entry",
        IO_BOUND,
        1,
        data_entry
    );

    initialize_process(
        &processes[3],
        "Inventory Management",
        IO_BOUND,
        1,
        inventory_management
    );

    initialize_process(
        &processes[4],
        "Statistical Calculator",
        MIXED,
        2,
        statistical_calculator
    );


    int failed = 0;

    // Create all child processes in a suspended state
    for (int i = 0; i < PROCESS_COUNT; i++)
    {
        processes[i].pid = create_process(processes[i].workload);

        if (processes[i].pid < 0) {
            failed = 1;
            continue;
        }

        processes[i].state = READY;

        printf("Created %s. PID: %d\n",
            processes[i].name,
            processes[i].pid);
    }

    

    for (int i = 0; i < PROCESS_COUNT; i++)
    {
        printf("\nDispatching %s\n", processes[i].name);
        fflush(stdout);

        while (processes[i].state == READY) {
            // printf("\nExecuting %s for %d ms\n",processes[i].name, INITIAL_QUANTUM);
            // fflush(stdout);

            int result = execute_quantum(&processes[i], INITIAL_QUANTUM);

            if (result < 0) {
                failed = 1;
                break;
            }

            if (result == 1) {
                printf("%s terminated.\n", processes[i].name);
            } 
        }

        if (failed) break;
    }



    if (failed) {

        // Terminate and reap all remaining child processes
        for (int i = 0; i < PROCESS_COUNT; i++)
        {
            if (processes[i].pid > 0 && processes[i].state != TERMINATED) {
                
                kill(processes[i].pid, SIGKILL);

                pid_t result;

                do {
                    result = waitpid(processes[i].pid, NULL, 0);
                } while (result < 0 && errno == EINTR);

                if (result > 0) {
                    processes[i].state = TERMINATED;
                }
            }
        }
        
        printf("\nProcess management encountered an error.\n");
        return 1;
    }


    printf("\nAll child processes terminated.\n");
    return 0;
}
