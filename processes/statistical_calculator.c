#include <stdio.h>
#include <unistd.h>
#include "processes.h"

void statistical_calculator(void)
{
    int limit;
    double sum = 0;
    double sum_squared = 0;

    printf("Statistical Calculator started. PID: %d\n", getpid());

    printf("Enter dataset size: ");
    fflush(stdout);

    if (scanf("%d", &limit) != 1 || limit <= 0 || limit > 100000000)
    {
        printf("Invalid dataset size.\n");
        return;
    }

    printf("Calculating statistics...\n");

    for (int i = 1; i <= limit; i++)
    {
        sum += i;
        sum_squared += (double)i * i;
    }

    double mean = sum / limit;
    double variance = (sum_squared / limit) - (mean * mean);

    printf("Dataset size: %d\n", limit);
    printf("Sum: %.2f\n", sum);
    printf("Mean: %.2f\n", mean);
    printf("Variance: %.2f\n", variance);

    printf("Statistical Calculator finished.\n");
}