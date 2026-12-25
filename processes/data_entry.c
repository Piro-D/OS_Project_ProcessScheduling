
#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
#include "processes.h"
#include "../scheduler/process.h"

// InputOutput bound process
// Asks for 5 student name and scores
void data_entry(void)
{
    char name[50];
    int score;
    int input_result;

    printf("Data Entry started. PID: %d\n", getpid());

    if (mkdir("data", 0755) == -1 && errno != EEXIST) {
        perror("Failed to create data directory");
        return;
    }

    FILE *file = fopen("data/students.csv", "w");

    if (file == NULL) {
        perror("Failed to open data/students.csv");
        return;
    }


    fprintf(file, "Name,Score\n");


    for (int i = 0; i < 5; i++) {
        printf("\nStudent %d\n", i + 1);

        printf("Enter student name: ");
        fflush(stdout);

        // Input 1
        begin_input();
        input_result = scanf(" %49[^\n]", name);
        end_input();

        if (input_result != 1) {
            fclose(file);
            return;
        }

        printf("Enter student score: ");
        fflush(stdout);

        // Input 2
        begin_input();
        input_result = scanf("%d", &score);
        end_input();


        if (input_result != 1) {
            fclose(file);
            return;
        }

        if (score < 0 || score > 100) {
            printf("Invalid score.\n");
            fclose(file);
            return;
        }

        fprintf(file, "%s,%d\n", name, score);
        printf("Recorded: %s, Score: %d\n", name, score);
    }

    fclose(file);

    printf("Student records saved to data/students.csv\n");
    printf("Data Entry finished.\n");
}
