#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

#include "config.h"
#include "currency.h"
#include "input.h"

int main(void) {
    int balance = 0;

    puts("=== Vending Machine Controller (C11 Foundation) ===");
    fputs("Accepted Yen denominations:", stdout);
    for (int i = 0; i < NUM_DENOMINATIONS; ++i) {
        printf(" %d", VALID_DENOMINATIONS[i]);
    }
    puts("\nEnter 0 to exit.");

    for (;;) {
        int amount = 0;
        InputStatus status = input_read_int("Insert Yen (0 to exit): ", &amount);

        if (status == INPUT_EOF) {
            puts("\nEOF received. Exiting.");
            break;
        }
        if (status == INPUT_OVERFLOW) {
            puts("Error: Input exceeded buffer limit and was safely flushed.");
            continue;
        }
        if (status == INPUT_INVALID) {
            puts("Error: Please enter a valid whole number.");
            continue;
        }

        if (amount == 0) {
            break;
        }

        if (!currency_is_valid_denomination(amount)) {
            printf("Rejected: %d JPY is not an accepted denomination.\n", amount);
            continue;
        }

        if (balance > INT_MAX - amount) {
            puts("Error: Balance limit reached.");
            continue;
        }

        balance += amount;
        printf("Accepted %d JPY. Current balance: %d JPY\n", amount, balance);
    }

    printf("Final balance: %d JPY\n", balance);
    return 0;
}
