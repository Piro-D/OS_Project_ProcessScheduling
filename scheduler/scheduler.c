#include <stdio.h>
#include <time.h>
#include "scheduler.h"
#include "cpu_stats.h"
#include "monitor.h"

// Check for children stopped by end_input(), even when no process is ready.
static int refresh_input_states(PCB processes[], int count, int *io_owner)
{
    int remaining = 0;

    for (int i = 0; i < count; i++) {
        if (processes[i].state == NEW || processes[i].state == TERMINATED) continue;

        if (update_input_state(&processes[i]) < 0) return -1;

        if (processes[i].state != TERMINATED) remaining++;
    }

    if (*io_owner >= 0 && processes[*io_owner].state == TERMINATED) {
        *io_owner = -1;
    }

    // note to self : remaining is the number of started processes that have not been terminated yet
    return remaining;
}



// Adjusts the quantum based on CPU utilization and enforces its limits.
static int adjust_quantum(int quantum, double utilization) {
    // Validate CPU utilization
    if (utilization < 0 || utilization > 100) {
        return quantum;
    }

    // Adjust quantum based on CPU utilization
    if (utilization < 40.0){
        quantum = (int)(quantum * 1.2);
    }
    else if (utilization > 80.0){
        quantum = (int)(quantum * 0.8);
    }

    // Enforce quantum limits
    if (quantum > MAX_QUANTUM){
        quantum = MAX_QUANTUM;
    }
    else if (quantum < MIN_QUANTUM){
        quantum = MIN_QUANTUM;
    }

    return quantum;
}



// Schedules processes in rotation using a fixed quantum until they terminate.
int schedule_round_robin(PCB processes[], int count, int quantum) {
    int remaining = 0;
    int io_owner = -1;
    double utilization = -1.0;

    // Count successfully created processes
    for (int i = 0; i < count; i++) {
        if (processes[i].state == READY || processes[i].state == BLOCKED) {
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
        utilization
    );

    // Continue until all processes terminate
    while (remaining > 0) {
        remaining = refresh_input_states(processes, count, &io_owner);
        if (remaining < 0) return -1;
        int ran_process = 0;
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
            ran_process = 1;
            CPUStats before, after;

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
                utilization
            );

            int result = execute_quantum(&processes[i], quantum);

            // Handle execution errors
            if (result < 0) {
                return -1;
            }

            // Calculate CPU utilization
            if (result == 0 && read_before == 0) {
                if (read_cpu_stats(&after) == 0) {
                    double measured = calculate_cpu_utilization(
                        before, after
                    );
                    if (measured >= 0) utilization = measured;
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

        if (!ran_process) {
            display_monitor(processes, count, "Round Robin", quantum, quantum, utilization);
            if (remaining > 0) {
                struct timespec delay = {0, 10000000L};
                nanosleep(&delay, NULL);
            }
        }
    }

    return 0;
}



// Schedules processes in rotation using a quantum adjusted by system CPU utilization.
int schedule_dqts(PCB processes[], int count, int quantum) {
    int remaining = 0;
    int io_owner = -1;
    double utilization = -1.0;
    int previous_quantum = quantum;

    // Count successfully created processes
    for (int i = 0; i < count; i++) {
        if (processes[i].state == READY || processes[i].state == BLOCKED) {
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
        utilization
    );

    // Continue until all processes terminate
    while (remaining > 0) {
        remaining = refresh_input_states(processes, count, &io_owner);
        if (remaining < 0) return -1;
        
        int ran_process = 0;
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
            ran_process = 1;
            CPUStats before, after;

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
                utilization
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

                    double measured = calculate_cpu_utilization(
                        before, after
                    );

                    // Adjust quantum for the next process
                    if (measured >= 0) {
                        utilization = measured;
                        previous_quantum = quantum;
                        quantum = adjust_quantum(
                            quantum, measured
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
        if (!ran_process) {

            display_monitor(processes, count, "DQTS", previous_quantum, quantum, utilization);
            
            if (remaining > 0) {
                struct timespec delay = {0, 10000000L};
                nanosleep(&delay, NULL);
            }
        }
    }

    return 0;
}
