#include <stdio.h>

#include "input.h"
#include "machine.h"
#include "storage.h"
#include "types.h"

int main(void) {
    VendingMachine machine;
    machine_init(&machine);

    puts("=== Vending Machine Controller (C11) ===");
    printf("State: %s\n", machine_state_name(machine.state));
    printf("Max balance: %d JPY\n", MAX_BALANCE);
    printf("Inventory file (%s): %s\n",
           DATA_INVENTORY_PATH,
           storage_file_accessible(DATA_INVENTORY_PATH) ? "accessible" : "missing");

    fputs("Accepted Yen denominations:", stdout);
    for (int i = 0; i < COIN_TYPES; ++i) {
        printf(" %d", VALID_DENOMINATIONS[i]);
    }
    puts("\n");

    for (;;) {
        printf("[%s] Balance: %d JPY\n",
               machine_state_name(machine.state),
               machine.current_balance);
        puts("1. Insert Coin");
        puts("2. Refund Balance");
        puts("0. Exit");

        int choice = 0;
        InputStatus status = input_read_int("Select option: ", &choice);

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

        if (choice == 0) {
            break;
        }

        if (choice == 1) {
            int amount = 0;
            InputStatus coin_status = input_read_int("Insert Yen: ", &amount);

            if (coin_status == INPUT_EOF) {
                puts("\nEOF received. Exiting.");
                break;
            }
            if (coin_status == INPUT_OVERFLOW) {
                puts("Error: Input exceeded buffer limit and was safely flushed.");
                continue;
            }
            if (coin_status == INPUT_INVALID) {
                puts("Error: Please enter a valid whole number.");
                continue;
            }

            if (machine_insert_coin(&machine, amount)) {
                printf("Accepted %d JPY. Balance: %d JPY\n",
                       amount, machine.current_balance);
            } else {
                printf("Rejected (%s).\n", machine_error_name(machine.last_error));
                (void)storage_log_error(LOG_ERROR_PATH,
                                        machine.last_error,
                                        "Rejected coin input");
            }
        } else if (choice == 2) {
            int refunded = machine_refund(&machine);
            printf("Refunded: %d JPY\n", refunded);
            if (refunded > 0) {
                (void)storage_log_transaction(LOG_TRANSACTIONS_PATH, "REFUND");
            }
        } else {
            puts("Invalid menu option.");
        }
    }

    if (machine.current_balance > 0) {
        int refunded = machine_refund(&machine);
        printf("Returning remaining balance: %d JPY\n", refunded);
        if (refunded > 0) {
            (void)storage_log_transaction(LOG_TRANSACTIONS_PATH, "REFUND");
        }
    }

    return 0;
}
