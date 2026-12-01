#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <sys/types.h>

pid_t create_process(void (*workload)(void));

#endif