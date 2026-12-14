#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <errno.h>
#include <time.h>
#include <sys/resource.h>
#include "process.h"

// Creates a child process and waits for it to stop before running its workload.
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


    if (!WIFSTOPPED(status)) {
        fprintf(stderr, "Child failed to suspend\n");
        return -1;
    }

    return pid;
}




// Initializes a process control block with its details and default values.
void initialize_process(PCB *process, const char *name, ProcessType type, int priority, void (*workload)(void))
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
    process->linux_state = '?';

}


// Resumes a ready process and marks it as running.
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



// Returns the CPU time used by a live process in milliseconds.
static double get_process_cpu_time(pid_t pid) {
    clockid_t clock_id;
    struct timespec cpu_time;

    if (clock_getcpuclockid(pid, &clock_id) != 0) {
        return -1.0;
    }

    if (clock_gettime(clock_id, &cpu_time) == -1){
        return -1.0;
    }

    return cpu_time.tv_sec * 1000.0 + cpu_time.tv_nsec / 1000000.0;
}




// Returns the total user and system CPU time in milliseconds.
static double get_final_cpu_time(struct rusage *usage)
{
    double user_time = usage->ru_utime.tv_sec * 1000.0 + usage->ru_utime.tv_usec / 1000.0;

    double system_time = usage->ru_stime.tv_sec * 1000.0 + usage->ru_stime.tv_usec / 1000.0;

    return user_time + system_time;
}




// Stops a running process and updates its state and CPU time.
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



// Returns the monotonic clock time in milliseconds.
static double current_time_ms(void) {
    struct timespec time;

    clock_gettime(CLOCK_MONOTONIC, &time);

    return time.tv_sec * 1000.0 + time.tv_nsec / 1000000.0;
}



// Reads the Linux process state from /proc.
static char get_process_state(pid_t pid)
{
    char path[64];
    char line[256];
    char state = '?';

    snprintf(path, sizeof(path),
             "/proc/%d/status", (int)pid);

    FILE *file = fopen(path, "r");

    if (file == NULL) {
        return '?';
    }

    while (fgets(line, sizeof(line), file) != NULL) {

        if (sscanf(line, "State: %c", &state) == 1) {
            break;
        }
    }

    fclose(file);

    return state;
}



// Runs an already resumed process until its quantum expires or it terminates.
int execute_quantum(PCB *process, int quantum) {

    if (quantum <= 0 || process->pid <= 0 || process->state != RUNNING) {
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

        if(result < 0) {
            if(errno == EINTR) continue;

            perror("wait4 failed");
            return -1;
        }

        struct timespec delay = {0, 1000000L};
        nanosleep(&delay, NULL);

    }


    process->linux_state = get_process_state(process->pid);

    return suspend_process(process);
}
