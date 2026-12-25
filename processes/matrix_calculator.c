
#include <stdio.h>
#include <unistd.h>
#include "processes.h"

#define SIZE 1500

// CPU Bound Process
// Createstwo 1500x1500 matrix, and multiplies them
void matrix_calculator(void)
{
    static int A[SIZE][SIZE];
    static int B[SIZE][SIZE];
    static int C[SIZE][SIZE];

    long long checksum = 0;

    printf("Matrix Calculator started. PID: %d\n", getpid());

    // Initialize the matrixes
    for (int i = 0; i < SIZE; i++){
        for (int j = 0; j < SIZE; j++){
            A[i][j] = (i + j) % 10;
            B[i][j] = (i * j) % 10;
            C[i][j] = 0;
        }
    }

    // Matrix multiplication part
    for (int i = 0; i < SIZE; i++){
        for (int j = 0; j < SIZE; j++){
            for (int k = 0; k < SIZE; k++){
                C[i][j] += A[i][k] * B[k][j];
            }

            checksum += C[i][j];
        }
    }

    printf("Matrix dimensions: %d x %d\n", SIZE, SIZE);
    printf("Result checksum: %lld\n", checksum);
    printf("Matrix Calculator finished.\n");
}
