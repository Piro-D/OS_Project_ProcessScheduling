#include <stdio.h>
#include "cpu_stats.h"

// Both of these functions are referenced in scheduler.c in both Round Robin and DQTS

// Reads total and idle CPU counters for the whole system from /proc/stat.
int read_cpu_stats(CPUStats *stats) {
    FILE *file = fopen("/proc/stat", "r");

    if (file == NULL) {
        perror("Failed to open /proc/stat");
        return -1;
    }

    unsigned long long user, nice, system, idle;
    unsigned long long iowait, irq, softirq, steal;

    int result = fscanf(file, "cpu %llu %llu %llu %llu %llu %llu %llu %llu", &user, &nice, &system, &idle, &iowait, &irq, &softirq, &steal );

    fclose(file);

    if (result != 8) {
        fprintf(stderr, "Failed to read CPU statistics\n");
        return -1;
    }

    stats->idle = idle + iowait;
    stats->total = user + nice + system + idle + iowait + irq + softirq + steal;

    return 0;
}

/* 
Note to self : 
- '/proc/stat' is a file from the linux kernel that contains system stats
- '/proc/stat' looks something like 'cpu 12345 100 2345 1234 ... '
-  The sequence of numbers represent the accumulated CPU time for running programs, doing kernel work, being idle, waiting for IO, etc.
 */



// Calculates the system CPU utilization percentage between two samples.
double calculate_cpu_utilization( CPUStats before, CPUStats after) {

    if (after.total <= before.total || after.idle < before.idle) {
        return -1.0;
    }

    unsigned long long total_diff = after.total - before.total;
    unsigned long long idle_diff = after.idle - before.idle;

    if (idle_diff > total_diff) {
        return -1.0;
    }

    return (1.0 - (double)idle_diff / total_diff) * 100.0;
}


/* 
Note to self : 
- The final equation basically means what percentage of the measured CPU time was busy
- total represents the CPU time since boot, so we use after - before to calculate the difference between the start and end of quantum
 */