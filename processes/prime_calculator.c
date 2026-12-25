
#include <stdio.h>
#include <unistd.h>
#include "processes.h"

// CPU Bound Process
// Checks every number between 0 to 10000000 if their a prime number or not, then prints the number of prime numbers
void prime_calculator(void)
{
    int limit = 10000000;
    int count = 0;

    printf("Prime Calculator started. PID: %d\n", getpid());

    for (int n = 2; n <= limit; n++){
        int is_prime = 1;

        for (int i = 2; i * i <= n; i++){
            if (n % i == 0){
                is_prime = 0;
                break;
            }
        }

        if (is_prime){
            count++;
        }
    }

    printf("Total prime numbers: %d\n", count);
    printf("Prime Calculator finished.\n");
}
