
#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
#include "processes.h"
#include "../scheduler/process.h"

// InputOutput Bound Process
// Asks for 5 product names, quantity, and price
// Results are saved to data/inventory.csv
void inventory_management(void)
{
    char product[50];
    int quantity;
    double price;
    double total_value = 0;
    int input_result;

    printf("Inventory Management started. PID: %d\n", getpid());

    if (mkdir("data", 0755) == -1 && errno != EEXIST){
        perror("Failed to create data directory");
        return;
    }

    FILE *file = fopen("data/inventory.csv", "w");

    if (file == NULL) {
        perror("Failed to open data/inventory.csv");
        return;
    }

    fprintf(file, "Product,Quantity,Price,Value\n");

    for (int i = 0; i < 5; i++) {
        printf("\nProduct %d\n", i + 1);

        printf("Enter product name: ");
        fflush(stdout);
        
        // input 1
        begin_input();
        input_result = scanf(" %49[^\n]", product);
        end_input();

        if (input_result != 1){
            fclose(file);
            return;
        }

        printf("Enter quantity: ");
        fflush(stdout);

        // input 2
        begin_input();
        input_result = scanf("%d", &quantity);
        end_input();

        if (input_result != 1 || quantity < 0) {
            printf("Invalid quantity.\n");
            fclose(file);
            return;
        }

        printf("Enter unit price: ");
        fflush(stdout);

        // Input 3
        begin_input();
        input_result = scanf("%lf", &price);
        end_input();

        if (input_result != 1 || price < 0) {
            printf("Invalid price.\n");
            fclose(file);
            return;
        }

        double value = quantity * price;
        total_value += value;

        fprintf(file, "%s,%d,%.2f,%.2f\n",product, quantity, price, value);
        printf("Product value: %.2f\n", value);
    }

    fclose(file);

    printf("Total inventory value: %.2f\n", total_value);
    printf("Inventory records saved to data/inventory.csv\n");
    printf("Inventory Management finished.\n");
}
