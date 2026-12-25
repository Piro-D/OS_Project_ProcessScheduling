#ifndef PROCESS_H
#define PROCESS_H

#include <sys/types.h>

// The states for the processes
typedef enum{
    NEW,
    READY,
    RUNNING,
    BLOCKED, // Waiting for input; not eligible for a CPU turn.
    TERMINATED
} ProcessState;


// Process Type
typedef enum{
    CPU_BOUND,
    IO_BOUND,
    MIXED
} ProcessType;


// Process Control Block
typedef struct
{
    pid_t pid;
    char name[50];
    ProcessType type;
    ProcessState state;
    int priority;
    void (*workload)(void);

    double burst_time;
    volatile int *input_waiting; // Shared with the child: 1 while reading input.
} PCB;

pid_t create_process(PCB *process);

// Workloads call these immediately before and after an ordinary scanf().
void begin_input(void);
void end_input(void);

// Check whether a blocked child has stopped after completing input.
int update_input_state(PCB *process);

void release_input_state(PCB *process);



// Initialization Function for processes
void initialize_process(
    PCB *process,
    const char *name,
    ProcessType type,
    int priority,
    void (*workload)(void)
);

// Function for process resumption
int resume_process(PCB *process);

// Function to suspend process
int suspend_process(PCB *process);

// Returns -1 on error, 0 on quantum expiry, 1 on exit, 2 on an input yield.
int execute_quantum(PCB *process, int quantum);

#endif
