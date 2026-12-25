#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <errno.h>
#include <time.h>
#include <sys/resource.h>
#include <sys/mman.h>
#include "process.h"

// Each child uses its own shared flag, allocated before fork().
static volatile int *child_input_waiting;
static double get_final_cpu_time(struct rusage *usage);

void begin_input(void)
{
    *child_input_waiting = 1;
}

void end_input(void)
{
    *child_input_waiting = 0;
    // Input is finished. Wait for the scheduler before continuing computation.
    raise(SIGSTOP);
}

void release_input_state(PCB *process)
{
    if (process->input_waiting != NULL) {
        munmap((void *)process->input_waiting, sizeof(int));
        process->input_waiting = NULL;
    }
}

int update_input_state(PCB *process)
{
    if (process->state != BLOCKED) return 0;

    int status;
    struct rusage usage;
    pid_t result = wait4(process->pid, &status, WNOHANG | WUNTRACED, &usage);
    if (result < 0) return errno == EINTR ? 0 : -1;
    if (result > 0 && WIFSTOPPED(status)) {
        // end_input() stopped the child; it can now wait for a CPU turn.
        process->state = READY;
    } else if (result > 0 && (WIFEXITED(status) || WIFSIGNALED(status))) {
        process->burst_time = get_final_cpu_time(&usage);
        process->state = TERMINATED;
        release_input_state(process);
    }
    return 0;
}

// Creates a child process and waits for it to stop before running its workload.
pid_t create_process(PCB *process) {
    process->input_waiting = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    
    if (process->input_waiting == MAP_FAILED) {
        process->input_waiting = NULL;
        perror("Shared input flag failed");
        return -1;
    }

    *process->input_waiting = 0;
    fflush(stdout);
    pid_t pid = fork();

    if (pid < 0) {
        release_input_state(process);
        perror("Fork failed");
        return -1;
    }
    else if (pid == 0) {
        child_input_waiting = process->input_waiting;
        // The child process suspends itself
        raise(SIGSTOP);
        
        process->workload();
        exit(0);
    }

    int status;
    pid_t result;

    do {
        result = waitpid(pid, &status, WUNTRACED);

    } while (result < 0 && errno == EINTR);


    if(result < 0) {
        perror("waitpid failed");
        kill(pid, SIGKILL);
        while (waitpid(pid, NULL, 0) < 0 && errno == EINTR) {}
        release_input_state(process);
        return -1;
    }


    if (!WIFSTOPPED(status)) {
        fprintf(stderr, "Child failed to suspend\n");
        release_input_state(process);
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
    process->input_waiting = NULL;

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
        release_input_state(process);
        return 1;
    }

    return -1;
}



// Returns the clock time in milliseconds.
static double current_time_ms(void) {
    struct timespec time;

    clock_gettime(CLOCK_MONOTONIC, &time);

    return time.tv_sec * 1000.0 + time.tv_nsec / 1000000.0;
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
        result = wait4(process->pid, &status, WNOHANG | WUNTRACED, &usage);

        if(result > 0){
            if (WIFEXITED(status) || WIFSIGNALED(status)) {
                process->burst_time = get_final_cpu_time(&usage);

                process->state = TERMINATED;
                release_input_state(process);
                return 1;
            }
            if (WIFSTOPPED(status)) {
                process->state = READY;
                double cpu_time = get_process_cpu_time(process->pid);
                if (cpu_time >= 0) process->burst_time = cpu_time;
                return 2;
            }
        }

        if(result < 0) {
            if(errno == EINTR) continue;

            perror("wait4 failed");
            return -1;
        }

        if (*process->input_waiting) {
            process->state = BLOCKED;
            double cpu_time = get_process_cpu_time(process->pid);
            if (cpu_time >= 0) process->burst_time = cpu_time;
            return 2;
        }

        struct timespec delay = {0, 1000000L};
        nanosleep(&delay, NULL);

    }


    int result_code = suspend_process(process);

    // If input began just before SIGSTOP, let the child complete its read.
    if (result_code == 0 && *process->input_waiting) {
        if (kill(process->pid, SIGCONT) < 0) return -1;
        process->state = BLOCKED;
        return 2;
    }

    return result_code;
}
