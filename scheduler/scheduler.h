#ifndef SCHEDULER_H
#define SCHEDULER_H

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
} PCB;

#endif