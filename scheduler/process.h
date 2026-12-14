#ifndef PROCESS_H
#define PROCESS_H

#include <sys/types.h>

// Helper Function to create new processes
pid_t create_process(void (*workload)(void));


// The states for the processes
typedef enum{
    NEW,
    READY,
    RUNNING,
    BLOCKED,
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
    char linux_state;
} PCB;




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

// Runs an already resumed process for the allocated quantum.
int execute_quantum(PCB *process, int quantum);

#endif
