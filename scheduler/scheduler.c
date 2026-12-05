#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <errno.h>
#include "scheduler.h"

// Creates the processes
pid_t create_process(void (*workload)(void))
{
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
int resume_process(PCB *process)
{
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



