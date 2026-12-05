
#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
#include "processes.h"

void inventory_management(void)
{
    char product[50];
    int quantity;
    double price;
    double total_value = 0;

    printf("Inventory Management started. PID: %d\n", getpid());

    if (mkdir("data", 0755) == -1 && errno != EEXIST)
    {
        perror("Failed to create data directory");
        return;
    }

    FILE *file = fopen("data/inventory.csv", "w");

    if (file == NULL)
    {
        perror("Failed to open data/inventory.csv");
        return;
    }

    fprintf(file, "Product,Quantity,Price,Value\n");

    for (int i = 0; i < 5; i++)
    {
        printf("\nProduct %d\n", i + 1);

        printf("Enter product name: ");
        fflush(stdout);

        if (scanf(" %49[^\n]", product) != 1)
        {
            fclose(file);
            return;
        }

        printf("Enter quantity: ");
        fflush(stdout);

        if (scanf("%d", &quantity) != 1 || quantity < 0)
        {
            printf("Invalid quantity.\n");
            fclose(file);
            return;
        }

        printf("Enter unit price: ");
        fflush(stdout);

        if (scanf("%lf", &price) != 1 || price < 0)
        {
            printf("Invalid price.\n");
            fclose(file);
            return;
        }

        double value = quantity * price;
        total_value += value;

        fprintf(file, "%s,%d,%.2f,%.2f\n",
                product, quantity, price, value);

        printf("Product value: %.2f\n", value);
    }

    fclose(file);

    printf("Total inventory value: %.2f\n", total_value);
    printf("Inventory records saved to data/inventory.csv\n");
    printf("Inventory Management finished.\n");
}
