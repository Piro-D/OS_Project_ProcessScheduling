
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "processes.h"
#include "../scheduler/process.h"

// Mixed process between CPU and IO bound
// Ask for dataset size and maximum value, then generates that much random integers
// It calculates the minimum, maximum, sum, mean, and variance

void statistical_calculator(void)
{
    int limit;
    int range;
    double sum = 0;
    double sum_squared = 0;
    int input_result;

    printf("Statistical Calculator started. PID: %d\n", getpid());

    printf("Enter dataset size: ");
    fflush(stdout);

    // input 1
    begin_input();
    input_result = scanf("%d", &limit);
    end_input();

    if (input_result != 1 || limit <= 0 || limit > 100000000) {
        printf("Invalid dataset size.\n");
        return;
    }

    printf("Enter maximum dataset value: ");
    fflush(stdout);

    // Input 2
    begin_input();
    input_result = scanf("%d", &range);
    end_input();

    if (input_result != 1 || range <= 0 || range > 1000000) {
        printf("Invalid maximum value.\n");
        return;
    }


    srand(42);
    int minimum = range;
    int maximum = 0;

    // start of actual calculation part
    printf("Calculating statistics...\n");
    for (int i = 0; i < limit; i++) {
        int value = rand() % range + 1;

        sum += value;
        sum_squared += (double)value * value;

        if (value < minimum){
            minimum = value;
        }
        if (value > maximum){
            maximum = value;
        }
    }

    double mean = sum / limit;
    double variance = (sum_squared / limit) - (mean * mean);


    printf("\nDataset size: %d\n", limit);
    printf("Minimum: %d\n", minimum);
    printf("Maximum: %d\n", maximum);
    printf("Sum: %.2f\n", sum);
    printf("Mean: %.2f\n", mean);
    printf("Variance: %.2f\n", variance);

    printf("Statistical Calculator finished.\n");
}
