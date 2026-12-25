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



    int choice;

    printf("====================================\n");
    printf("     CPU Scheduling Simulator\n");
    printf("====================================\n");
    printf("1. Traditional Round Robin\n");
    printf("2. Dynamic Quantum Time-Sharing\n");
    printf("3. Exit\n");
    printf("Select scheduling algorithm: ");

    if (scanf("%d", &choice) != 1){
        printf("Invalid input.\n");
        return 1;
    }

    // Clear remaining characters from the input line
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
    }

    if (choice == 3) {
        return 0;
    }

    if (choice != 1 && choice != 2)
    {
        printf("Invalid selection.\n");
        return 1;
    }



    int failed = 0;

    // Create all child processes in a suspended state
    for (int i = 0; i < PROCESS_COUNT; i++)
    {
        processes[i].pid = create_process(&processes[i]);

        if (processes[i].pid < 0) {
            failed = 1;
            continue;
        }

        processes[i].state = READY;

        printf("Created %s. PID: %d\n",
            processes[i].name,
            processes[i].pid);
    }

    
    // Execute Round Robin scheduling
    if (!failed) {
        // if (schedule_round_robin(processes, PROCESS_COUNT, INITIAL_QUANTUM) < 0) {
        //     failed = 1;
        // }

        // if (schedule_dqts(processes, PROCESS_COUNT, INITIAL_QUANTUM) < 0) {
        //     failed = 1;
        // }




        if (!failed)
        {
            int result;

            if (choice == 1)
            {
                printf("\nStarting Traditional Round Robin...\n");

                result = schedule_round_robin(
                    processes,
                    PROCESS_COUNT,
                    INITIAL_QUANTUM
                );
            }
            else
            {
                printf("\nStarting Dynamic Quantum Time-Sharing...\n");

                result = schedule_dqts(
                    processes,
                    PROCESS_COUNT,
                    INITIAL_QUANTUM
                );
            }

            if (result < 0)
            {
                failed = 1;
            }
        }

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
            release_input_state(&processes[i]);
        }
        
        printf("\nProcess management encountered an error.\n");
        return 1;
    }


    printf("\nAll child processes terminated.\n");
    return 0;
}
