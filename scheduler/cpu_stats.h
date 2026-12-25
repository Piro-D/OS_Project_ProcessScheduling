#ifndef CPU_STATS_H
#define CPU_STATS_H

typedef struct {
    unsigned long long total;
    unsigned long long idle;
} CPUStats;


// Read cummulative CPU time
int read_cpu_stats(CPUStats *stats);

// Calculate system wide CPU util
double calculate_cpu_utilization(CPUStats before, CPUStats after);

#endif
