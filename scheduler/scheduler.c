#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <errno.h>
#include <time.h>
#include <sys/resource.h>
#include "scheduler.h"

typedef struct
{
    unsigned long long total;
    unsigned long long idle;
} CPUStats;

// Creates the processes
pid_t create_process(void (*workload)(void)) {
    fflush(stdout);
    pid_t pid = fork();

    if (pid < 0) {
        perror("Fork failed");
        return -1;
    }
    else if (pid == 0) {
        // The child process suspends itself
        raise(SIGSTOP);
        
        workload();
        exit(0);
    }

    int status;
    pid_t result;

    do {
        result = waitpid(pid, &status, WUNTRACED);
    } while (result < 0 && errno == EINTR);


    if(result < 0) {
        perror("waitpid failed");
        return -1;
    }

    if (!WIFSTOPPED(status))
    {
        fprintf(stderr, "Child failed to suspend\n");
        return -1;
    }

    return pid;
}


// Initialize the processes
void initialize_process(
    PCB *process, 
    const char *name, 
    ProcessType type, 
    int priority, 
    void (*workload)(void))
{

    process->pid = -1;

    // PCB->name is a character array in the scheduler header
    // snprintf is used to make sure that the name does not exceed the size of 50 characters
    snprintf(process->name, sizeof(process->name), "%s", name);

    process->type = type;
    process->state = NEW;
    process->priority = priority;
    process->workload = workload;
    process->burst_time = 0.0;

}


// Function to resume the process
int resume_process(PCB *process) {
    if (process->pid <= 0 || process->state != READY) {
        return -1;
    }

    if (kill(process->pid, SIGCONT) == -1) {
        perror("Failed to resume process");
        return -1;
    }

    process->state = RUNNING;

    return 0;
}

static double get_process_cpu_time(pid_t pid) {
    clockid_t clock_id;
    struct timespec cpu_time;

    if (clock_getcpuclockid(pid, &clock_id) != 0)
    {
        return -1.0;
    }

    if (clock_gettime(clock_id, &cpu_time) == -1)
    {
        return -1.0;
    }

    return cpu_time.tv_sec * 1000.0 + cpu_time.tv_nsec / 1000000.0;
}

static double get_final_cpu_time(struct rusage *usage)
{
    double user_time =
        usage->ru_utime.tv_sec * 1000.0 +
        usage->ru_utime.tv_usec / 1000.0;

    double system_time =
        usage->ru_stime.tv_sec * 1000.0 +
        usage->ru_stime.tv_usec / 1000.0;

    return user_time + system_time;
}


// Function to suspend the process

int suspend_process(PCB *process)
{
    if (process->pid <= 0 || process->state != RUNNING) {
        return -1;
    }

    if (kill(process->pid, SIGSTOP) == -1 && errno != ESRCH) {
        return -1;
    }

    int status;
    pid_t result;
    struct rusage usage;

    do {
        result = wait4(process->pid, &status, WUNTRACED, &usage );
    } while (result == -1 && errno == EINTR);

    if (result == -1) {
        return -1;
    }

    if (WIFSTOPPED(status)) {
        double cpu_time = get_process_cpu_time(process->pid);

        if (cpu_time >= 0) {
            process->burst_time = cpu_time;
        }

        process->state = READY;
        return 0;
    }

    if (WIFEXITED(status) || WIFSIGNALED(status)) {
        process->burst_time = get_final_cpu_time(&usage);

        process->state = TERMINATED;
        return 1;
    }

    return -1;
}



static double current_time_ms(void) {
    struct timespec time;

    clock_gettime(CLOCK_MONOTONIC, &time);

    return time.tv_sec * 1000.0 + time.tv_sec / 1000000.0;
}



int execute_quantum(PCB *process, int quantum) {
    if (quantum < 0) {
        return -1;
    }

    if (resume_process(process) < 0){
        return -1;
    }

    double start = current_time_ms();

    int status;
    pid_t result;
    struct rusage usage;

    while(current_time_ms() - start < quantum) {
        result = wait4(process->pid, &status, WNOHANG, &usage);

        if(result > 0){
            if (WIFEXITED(status) || WIFSIGNALED(status)) {
                process->burst_time =
                    get_final_cpu_time(&usage);

                process->state = TERMINATED;
                return 1;
            }
        }

        if(result <= 0) {
            if(errno == EINTR) continue;

            perror("wait4 failed");
            return -1;
        }

        struct timespec delay = {0, 1000000L};
        nanosleep(&delay, NULL);

    }

    return suspend_process(process);
}




static int read_cpu_stats(CPUStats *stats) {
    FILE *file = fopen("/proc/stat", "r");

    if (file == NULL) {
        perror("Failed to open /proc/stat");
        return -1;
    }

    unsigned long long user, nice, system, idle;
    unsigned long long iowait, irq, softirq, steal;

    int result = fscanf(file, "cpu %llu %llu %llu %llu %llu %llu %llu %llu", &user, &nice, &system, &idle, &iowait, &irq, &softirq, &steal );

    fclose(file);

    if (result != 8) {
        fprintf(stderr, "Failed to read CPU statistics\n");
        return -1;
    }

    stats->idle = idle + iowait;

    stats->total = user + nice + system + idle + iowait + irq + softirq + steal;

    return 0;
}




static double calculate_cpu_utilization( CPUStats before, CPUStats after) {
    if (after.total <= before.total || after.idle < before.idle) {
        return -1.0;
    }

    unsigned long long total_diff = after.total - before.total;

    unsigned long long idle_diff = after.idle - before.idle;

    if (idle_diff > total_diff) {
        return -1.0;
    }

    return (1.0 - (double)idle_diff / total_diff) * 100.0;
}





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



int schedule_round_robin(PCB processes[], int count, int quantum) {
    int remaining = 0;
    int io_owner = -1;

    // Count successfully created processes
    for (int i = 0; i < count; i++) {
        if (processes[i].state == READY) {
            remaining++;
        }
    }

    

    // Continue until all processes terminate
    while (remaining > 0) {
        for (int i = 0; i < count; i++) {
            if (processes[i].state != READY) {
                continue;
            }

            // Coordinate interactive processes
            if (processes[i].type == IO_BOUND ||processes[i].type == MIXED) {
                if (io_owner == -1) {
                    io_owner = i;
                }

                if (io_owner != i) {
                    continue;
                }
            }

            // Execute one quantum
            CPUStats before, after;
            int read_before = read_cpu_stats(&before);
            int result = execute_quantum(&processes[i], quantum);

            if (result == 0 && read_before == 0) {

                if (read_cpu_stats(&after) == 0) {

                    double utilization = calculate_cpu_utilization(before, after);

                    
                    if (utilization >= 0) {
                        int next_quantum = adjust_quantum(quantum, utilization);

                        printf("[CPU] System utilization: %.2f%% | "
                            "Current quantum: %d ms | "
                            "Proposed quantum: %d ms\n",
                            utilization, quantum, next_quantum);
                    }

                }
                
            }


            if (result < 0){
                return -1;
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
        }
    }

    return 0;
}




// Function for DQTS

int schedule_dqts(PCB processes[], int count, int quantum) {
    int remaining = 0;
    int io_owner = -1;

    for (int i = 0; i < count; i++) {
        if (processes[i].state == READY) {
            remaining++;
        }
    }

    while (remaining > 0) {
        for (int i = 0; i < count; i++) {

            if (processes[i].state != READY) {
                continue;
            }

            // Coordinate terminal input ownership
            if (processes[i].type == IO_BOUND || processes[i].type == MIXED) {
                
                if (io_owner == -1) {
                    io_owner = i;
                }

                if (io_owner != i) {
                    continue;
                }
            }

            // Measure initial CPU statistics
            CPUStats before, after;
            int read_before = read_cpu_stats(&before);

            // Execute the current quantum
            int result = execute_quantum(&processes[i], quantum);

            if (result == -1) {
                return -1;
            }

            // Process terminated
            if (result == 1) {
                remaining--;

                printf("\n%s terminated.\n", processes[i].name);

                if (io_owner == i) {
                    io_owner = -1;
                }

                continue;
            }

            // Quantum expired
            if (result == 0 && read_before == 0) {
                if (read_cpu_stats(&after) == 0) {
                    double utilization =
                        calculate_cpu_utilization(before, after);

                    if (utilization >= 0) {
                        int previous_quantum = quantum;

                        quantum = adjust_quantum( quantum, utilization );

                        printf(
                            "[DQTS] CPU: %.2f%% | "
                            "Previous: %d ms | "
                            "Current: %d ms | "
                            "Adjustment: %+d ms\n",
                            utilization,
                            previous_quantum,
                            quantum,
                            quantum - previous_quantum
                        );
                    }
                }
            }

        }
    }

    
    return 0;
}









