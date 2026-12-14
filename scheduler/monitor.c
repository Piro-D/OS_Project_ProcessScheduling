#include <stdio.h>
#include "monitor.h"

// Returns a display name for a Linux process state.
static const char *get_linux_state_name(char state)
{
    switch (state)
    {
        case 'R':
            return "RUNNABLE";

        case 'S':
            return "SLEEPING";

        case 'D':
            return "BLOCKED";

        case 'T':
            return "STOPPED";

        case 'Z':
            return "ZOMBIE";

        default:
            return "UNKNOWN";
    }
}


// Returns a display name for a scheduler process state.
static const char *get_state_name(ProcessState state) {
    switch (state) {
        case NEW:
            return "NEW";

        case READY:
            return "READY";

        case RUNNING:
            return "RUNNING";

        case BLOCKED:
            return "BLOCKED";

        case TERMINATED:
            return "TERMINATED";

        default:
            return "UNKNOWN";
    }
}

// Returns a display name for a process type.
static const char *get_process_type_name(ProcessType type)
{
    switch (type) {
        case CPU_BOUND:
            return "CPU-bound";

        case IO_BOUND:
            return "I/O-bound";

        case MIXED:
            return "Mixed";

        default:
            return "UNKNOWN";
    }
}




// Writes the scheduling dashboard to monitor.txt using a temporary file.
void display_monitor(PCB processes[],int count,const char *algorithm,int previous_quantum,int current_quantum,double utilization) {
    FILE *file = fopen("monitor.tmp", "w");

    if (file == NULL) {
        perror("Failed to open monitor file");
        return;
    }

    fprintf(file, "\n");
    fprintf(file, "============================\n");
    fprintf(file, "CPU Scheduling Monitor\n");
    fprintf(file, "============================\n");

    fprintf(file, "Algorithm       : %s\n", algorithm);
    fprintf(file, "Previous Quantum: %d ms\n", previous_quantum);
    fprintf(file, "Current Quantum : %d ms\n", current_quantum);


    if (utilization >= 0) {
        fprintf(file, "CPU Utilization : %.2f%%\n", utilization);
    }
    else {
        fprintf(file, "CPU Utilization : N/A\n");
    }
    

    fprintf(file, "Adjustment      : %+d ms\n", current_quantum - previous_quantum);

    fprintf(file, "\n");


    fprintf(file, "%-24s %-12s %12s %-12s %-15s\n", "Process", "Type", "CPU Time(ms)", "State", "Last Observed");
    fprintf(file, "------------------------------------------------------------------------------\n");

    for (int i = 0; i < count; i++) {
        
        fprintf(file, "%-24s %-12s %12.2f %-12s %-15s\n", 
            processes[i].name, // The name of the process
            get_process_type_name(processes[i].type),  // The type of process it is
            processes[i].burst_time,  // The CPU burst time of the process
            get_state_name(processes[i].state), // 
            processes[i].state == TERMINATED
                ? "TERMINATED"
                : get_linux_state_name(processes[i].linux_state)
        );

    }


    if (fclose(file) != 0) {
        perror("Failed to close monitor file");
        return;
    }

    if (rename("monitor.tmp", "monitor.txt") != 0) {
        perror("Failed to update monitor file");
    }
}
