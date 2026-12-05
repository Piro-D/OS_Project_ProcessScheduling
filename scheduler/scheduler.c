#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <errno.h>
#include <time.h>
#include "scheduler.h"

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


// Function to suspend the process
int suspend_process(PCB *process){
    if(process->pid <= 0 || process->state != RUNNING) {
        return -1;
    }

    if(kill(process->pid, SIGSTOP) == -1){
        perror("Failed to suspend the process");
        return -1;
    }

    int status;
    pid_t result;

    do {
        result = waitpid(process->pid, &status, WUNTRACED);
    } while(result < 0 && errno == EINTR);

    if(result < 0) {
        perror("waitpid failed");
        return -1;
    }

    if(WIFSTOPPED(status)){
        process->state = READY;
        return 0;
    }

    if (WIFSTOPPED(status) || WIFSIGNALED(status)){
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

    while(current_time_ms() - start < quantum) {
        result = waitpid(process->pid, &status, WNOHANG);

        if(result > 0){
            process->state = TERMINATED;
            return 1;
        }

        if(result < 0) {
            if(errno == EINTR) continue;

            perror("waitpid failed");
            return -1;
        }

        struct timespec delay = {0, 1000000L};
        nanosleep(&delay, NULL);

    }

    return suspend_process(process);
}




int schedule_round_robin(PCB processes[], int count, int quantum)
{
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
            int result = execute_quantum(&processes[i],quantum);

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




