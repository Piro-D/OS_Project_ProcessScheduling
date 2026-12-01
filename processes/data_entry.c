#include <stdio.h>
#include <unistd.h>
#include "processes.h"

void data_entry(void)
{
    char name[50];
    int score;

    printf("Data Entry started. PID: %d\n", getpid());

    for (int i = 0; i < 5; i++)
    {
        printf("\nStudent %d\n", i + 1);

        printf("Enter student name: ");
        fflush(stdout);

        if (scanf("%49s", name) != 1)
        {
            return;
        }

        printf("Enter student score: ");
        fflush(stdout);

        if (scanf("%d", &score) != 1)
        {
            return;
        }

        printf("Recorded: %s, Score: %d\n", name, score);
    }

    printf("Data Entry finished.\n");
}