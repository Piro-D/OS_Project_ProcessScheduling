#ifndef SCHEDULER_H
#define SCHEDULER_H

#define INITIAL_QUANTUM 100
#define MIN_QUANTUM 50
#define MAX_QUANTUM 1000

#include "process.h"

// Round Robin Function
int schedule_round_robin(PCB porcesses[], int count, int quantum);

// DQTS function
int schedule_dqts(PCB processes[], int count, int quantum);

#endif