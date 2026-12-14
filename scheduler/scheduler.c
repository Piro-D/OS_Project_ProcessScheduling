#include <stdio.h>
#include "scheduler.h"
#include "cpu_stats.h"
#include "monitor.h"

// Adjusts the quantum based on CPU utilization and enforces its limits.
static int adjust_quantum(int quantum, double utilization) {
    // Validate CPU utilization
    if (utilization < 0 || utilization > 100)
    {
        return quantum;
    }

    // Adjust quantum based on CPU utilization
    if (utilization < 40.0)
    {
        quantum = (int)(quantum * 1.2);
    }
    else if (utilization > 80.0)
    {
        quantum = (int)(quantum * 0.8);
    }

    // Enforce quantum limits
    if (quantum > MAX_QUANTUM)
    {
        quantum = MAX_QUANTUM;
    }
    else if (quantum < MIN_QUANTUM)
    {
        quantum = MIN_QUANTUM;
    }

    return quantum;
}


// Schedules processes in rotation using a fixed quantum until they terminate.
int schedule_round_robin(PCB processes[], int count, int quantum) {
    int remaining = 0;
    int io_owner = -1;

    // Count successfully created processes
    for (int i = 0; i < count; i++) {
        if (processes[i].state == READY) {
            remaining++;
        }
    }

    // Display initial process table
    display_monitor(
        processes,
        count,
        "Round Robin",
        quantum,
        quantum,
        -1.0
    );

    // Continue until all processes terminate
    while (remaining > 0) {
        for (int i = 0; i < count; i++) {

            if (processes[i].state != READY) {
                continue;
            }

            // Coordinate interactive processes
            if (processes[i].type == IO_BOUND ||
                processes[i].type == MIXED) {

                if (io_owner == -1) {
                    io_owner = i;
                }

                if (io_owner != i) {
                    continue;
                }
            }

            // Execute one quantum
            CPUStats before, after;
            double utilization = -1.0;

            int read_before = read_cpu_stats(&before);

            // Resume the process before displaying its running state.
            if (resume_process(&processes[i]) < 0) {
                return -1;
            }

            display_monitor(
                processes,
                count,
                "Round Robin",
                quantum,
                quantum,
                -1.0
            );

            int result = execute_quantum(&processes[i], quantum);

            // Handle execution errors
            if (result < 0) {
                return -1;
            }

            // Calculate CPU utilization
            if (result == 0 && read_before == 0) {
                if (read_cpu_stats(&after) == 0) {
                    utilization = calculate_cpu_utilization(
                        before, after
                    );
                }
            }

            // Process has terminated
            if (result == 1) {
                remaining--;

                printf("\n%s terminated.\n",
                       processes[i].name);

                // Release terminal input ownership
                if (io_owner == i) {
                    io_owner = -1;
                }
            }

            // Update monitoring dashboard
            display_monitor(
                processes,
                count,
                "Round Robin",
                quantum,
                quantum,
                utilization
            );
        }
    }

    return 0;
}



// Schedules processes in rotation using a quantum adjusted by system CPU utilization.
int schedule_dqts(PCB processes[], int count, int quantum) {
    int remaining = 0;
    int io_owner = -1;

    // Count successfully created processes
    for (int i = 0; i < count; i++) {
        if (processes[i].state == READY) {
            remaining++;
        }
    }

    // Display initial process table
    display_monitor(
        processes,
        count,
        "DQTS",
        quantum,
        quantum,
        -1.0
    );

    // Continue until all processes terminate
    while (remaining > 0) {
        for (int i = 0; i < count; i++) {

            if (processes[i].state != READY) {
                continue;
            }

            // Coordinate terminal input ownership
            if (processes[i].type == IO_BOUND ||
                processes[i].type == MIXED) {

                if (io_owner == -1) {
                    io_owner = i;
                }

                if (io_owner != i) {
                    continue;
                }
            }

            // Measure initial CPU statistics
            CPUStats before, after;
            double utilization = -1.0;
            int previous_quantum = quantum;

            int read_before = read_cpu_stats(&before);

            // Resume the process before displaying its running state.
            if (resume_process(&processes[i]) < 0) {
                return -1;
            }

            display_monitor(
                processes,
                count,
                "DQTS",
                previous_quantum,
                quantum,
                -1.0
            );

            // Execute the current quantum
            int result = execute_quantum(&processes[i], quantum);

            // Handle execution errors
            if (result < 0) {
                return -1;
            }

            // Quantum expired
            if (result == 0 && read_before == 0) {
                if (read_cpu_stats(&after) == 0) {

                    utilization = calculate_cpu_utilization(
                        before, after
                    );

                    // Adjust quantum for the next process
                    if (utilization >= 0) {
                        quantum = adjust_quantum(
                            quantum, utilization
                        );
                    }
                }
            }

            // Process has terminated
            if (result == 1) {
                remaining--;

                printf("\n%s terminated.\n",
                       processes[i].name);

                // Release terminal input ownership
                if (io_owner == i) {
                    io_owner = -1;
                }
            }

            // Update monitoring dashboard
            display_monitor(
                processes,
                count,
                "DQTS",
                previous_quantum,
                quantum,
                utilization
            );
        }
    }

    return 0;
}
