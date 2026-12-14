#ifndef MONITOR_H
#define MONITOR_H

#include "process.h"

void display_monitor(
    PCB processes[],
    int count,
    const char *algorithm,
    int previous_quantum,
    int current_quantum,
    double utilization
);

#endif
