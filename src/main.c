#include <stdbool.h>
#include <stdio.h>

#include "input.h"
#include "machine.h"
#include "storage.h"
#include "types.h"

static bool read_int_or_report(const char *prompt, int *out_value, bool *out_eof) {
    InputStatus status = input_read_int(prompt, out_value);
    if (status == INPUT_EOF) {
        puts("\nEOF received. Exiting.");
        if (out_eof != NULL) {
            *out_eof = true;
        }
        return false;
    }
    if (status == INPUT_OVERFLOW) {
        puts("Error: Input exceeded buffer limit and was safely flushed.");
        return false;
    }
    if (status == INPUT_INVALID) {
        puts("Error: Please enter a valid whole number.");
        return false;
    }
    return true;
}

static void print_items(const VendingMachine *machine) {
    puts("--- Items ---");
    for (int i = 0; i < machine->item_count; ++i) {
        const Item *item = &machine->items[i];
        if (item->stock > 0) {
            printf("  [%d] %-16s %4d JPY  (stock: %d)\n",
                   item->id, item->name, item->price, item->stock);
        } else {
            printf("  [%d] %-16s %4d JPY  (OUT OF STOCK)\n",
                   item->id, item->name, item->price);
        }
    }
}

static void print_coinbox_nonzero(const CoinBox *box) {
    bool printed = false;
    for (int i = 0; i < COIN_TYPES; ++i) {
        if (box->counts[i] > 0) {
            if (printed) {
                fputs(", ", stdout);
            }
            printf("%d JPY x%d", box->denoms[i], box->counts[i]);
            printed = true;
        }
    }
    if (!printed) {
        fputs("none", stdout);
    }
    printf(" (total: %d JPY)\n", machine_coinbox_total(box));
}

static void print_full_coinbox(const char *label, const CoinBox *box) {
    printf("--- %s ---\n", label);
    for (int i = 0; i < COIN_TYPES; ++i) {
        printf("  %4d JPY : %d\n", box->denoms[i], box->counts[i]);
    }
    printf("  Total    : %d JPY\n", machine_coinbox_total(box));
}

static bool handle_admin_mode(VendingMachine *machine, MachineState *restore_state) {
    bool eof = false;

    for (;;) {
        puts("\n=== ADMIN MODE ===");
        printf("Previous/Restore state: %s | Last error: %s | Jam test: %s\n",
               machine_state_name(*restore_state),
               machine_error_name(machine->last_error),
               machine->simulate_jam_next ? "ON" : "OFF");
        puts("1. Inspect Coin Inventory & Stock");
        puts("2. Restock Item");
        puts("3. Refill Coins (Add)");
        puts("4. Set / Empty Coin Count");
        puts("5. Toggle Jam Simulation");
        puts("6. View Logs (Transactions & Errors)");
        puts("7. Clear Error Lock");
        puts("0. Exit Admin Mode");

        int option = 0;
        if (!read_int_or_report("Admin option: ", &option, &eof)) {
            if (eof) {
                machine_admin_exit(machine, *restore_state);
                return true;
            }
            continue;
        }

        if (option == 0) {
            machine_admin_exit(machine, *restore_state);
            puts("Exited Admin Mode.");
            return false;
        }

        if (option == 1) {
            print_items(machine);
            print_full_coinbox("Permanent CoinBox", &machine->permanent_coins);
            print_full_coinbox("Inserted CoinBox (current session)", &machine->inserted_coins);
        } else if (option == 2) {
            int item_id = 0;
            int add_qty = 0;
            print_items(machine);
            if (!read_int_or_report("Item ID to restock: ", &item_id, &eof)) {
                if (eof) {
                    machine_admin_exit(machine, *restore_state);
                    return true;
                }
                continue;
            }
            if (!read_int_or_report("Quantity to add: ", &add_qty, &eof)) {
                if (eof) {
                    machine_admin_exit(machine, *restore_state);
                    return true;
                }
                continue;
            }
            if (machine_admin_restock_item(machine, item_id, add_qty)) {
                puts("Item restocked and saved.");
            } else {
                printf("Restock failed (%s).\n", machine_error_name(machine->last_error));
            }
        } else if (option == 3) {
            int denom = 0;
            int add_count = 0;
            print_full_coinbox("Permanent CoinBox", &machine->permanent_coins);
            if (!read_int_or_report("Denomination to refill (1000/500/100/50/10): ", &denom, &eof)) {
                if (eof) {
                    machine_admin_exit(machine, *restore_state);
                    return true;
                }
                continue;
            }
            if (!read_int_or_report("Count to add: ", &add_count, &eof)) {
                if (eof) {
                    machine_admin_exit(machine, *restore_state);
                    return true;
                }
                continue;
            }
            if (machine_admin_refill_coin(machine, denom, add_count)) {
                puts("Coins refilled and saved.");
            } else {
                printf("Refill failed (%s).\n", machine_error_name(machine->last_error));
            }
        } else if (option == 4) {
            int denom = 0;
            int new_count = 0;
            print_full_coinbox("Permanent CoinBox", &machine->permanent_coins);
            if (!read_int_or_report("Denomination to set (1000/500/100/50/10): ", &denom, &eof)) {
                if (eof) {
                    machine_admin_exit(machine, *restore_state);
                    return true;
                }
                continue;
            }
            if (!read_int_or_report("New coin count (0 to empty): ", &new_count, &eof)) {
                if (eof) {
                    machine_admin_exit(machine, *restore_state);
                    return true;
                }
                continue;
            }
            if (machine_admin_set_coin_count(machine, denom, new_count)) {
                printf("Coin count for %d JPY set to %d and saved.\n", denom, new_count);
            } else {
                printf("Set coin count failed (%s).\n", machine_error_name(machine->last_error));
            }
        } else if (option == 5) {
            bool enabled = machine_admin_toggle_jam(machine);
            printf("Jam simulation next dispense: %s\n", enabled ? "ON" : "OFF");
        } else if (option == 6) {
            puts("--- transactions.log ---");
            (void)storage_print_log(LOG_TRANSACTIONS_PATH);
            puts("--- error.log ---");
            (void)storage_print_log(LOG_ERROR_PATH);
        } else if (option == 7) {
            machine_admin_clear_error(machine, restore_state);
            puts("Error lock cleared. Machine will return to IDLE on exit.");
        } else {
            puts("Invalid admin option.");
        }
    }
}

int main(void) {
    VendingMachine machine;
    machine_init(&machine);

    if (!storage_file_accessible(DATA_INVENTORY_PATH)) {
        machine_load_defaults(&machine);
        if (!storage_save_inventory(DATA_INVENTORY_PATH, &machine)) {
            (void)storage_log_error(LOG_ERROR_PATH,
                                    ERR_STORAGE_IO,
                                    machine.state,
                                    "Failed to create default inventory");
        }
    } else if (!storage_load_inventory(DATA_INVENTORY_PATH, &machine)) {
        (void)storage_log_error(LOG_ERROR_PATH,
                                ERR_STORAGE_IO,
                                machine.state,
                                "Inventory load failed; loading defaults");
        machine_load_defaults(&machine);
        if (!storage_save_inventory(DATA_INVENTORY_PATH, &machine)) {
            (void)storage_log_error(LOG_ERROR_PATH,
                                    ERR_STORAGE_IO,
                                    machine.state,
                                    "Failed to write default inventory");
        }
    }

    puts("=== Vending Machine Controller (C11) ===");
    printf("Max balance: %d JPY | Accepted: 1000, 500, 100, 50, 10 JPY\n", MAX_BALANCE);

    bool eof = false;
    for (;;) {
        puts("");
        printf("[%s] Balance: %d JPY",
               machine_state_name(machine.state),
               machine.current_balance);
        if (machine.simulate_jam_next) {
            fputs(" [JAM TEST ARMED]", stdout);
        }
        puts("");

        if (machine.state == STATE_ERROR_LOCK) {
            printf("MACHINE LOCKED (%s). Normal sales disabled until Admin resets lock.\n",
                   machine_error_name(machine.last_error));
        }

        print_items(&machine);
        puts("1. Insert Money");
        puts("2. Select Item");
        puts("3. Cancel / Refund");
        puts("0. Exit");

        int choice = 0;
        if (!read_int_or_report("Select option: ", &choice, &eof)) {
            if (eof) {
                break;
            }
            continue;
        }

        if (choice == 0) {
            break;
        }

        if (choice == 99) {
            int pin = 0;
            if (!read_int_or_report("Enter Admin PIN: ", &pin, &eof)) {
                if (eof) {
                    break;
                }
                continue;
            }

            MachineState prev_state = machine.state;
            if (machine_admin_enter(&machine, pin, &prev_state)) {
                if (handle_admin_mode(&machine, &prev_state)) {
                    break;
                }
            } else {
                printf("Access denied (%s).\n", machine_error_name(ERR_INVALID_INPUT));
            }
            continue;
        }

        if (machine.state == STATE_ERROR_LOCK) {
            printf("Blocked: Machine is in ERROR_LOCK (%s). Admin required.\n",
                   machine_error_name(machine.last_error));
            continue;
        }

        if (choice == 88) {
            bool enabled = machine_admin_toggle_jam(&machine);
            printf("[TEST] Jam simulation next dispense: %s\n", enabled ? "ON" : "OFF");
        } else if (choice == 1) {
            int amount = 0;
            if (!read_int_or_report("Insert Yen (10/50/100/500/1000): ", &amount, &eof)) {
                if (eof) {
                    break;
                }
                continue;
            }

            if (machine_insert_money(&machine, amount)) {
                printf("Accepted %d JPY. Current balance: %d JPY\n",
                       amount, machine.current_balance);
            } else {
                printf("Rejected (%s).\n", machine_error_name(machine.last_error));
            }
        } else if (choice == 2) {
            int item_id = 0;
            if (!read_int_or_report("Enter Item ID: ", &item_id, &eof)) {
                if (eof) {
                    break;
                }
                continue;
            }

            Item dispensed;
            CoinBox returned_coins;
            int returned_total = 0;

            if (machine_select_and_dispense(&machine, item_id, &dispensed,
                                            &returned_coins, &returned_total)) {
                printf("Dispensed: %s (%d JPY). Remaining stock: %d\n",
                       dispensed.name, dispensed.price, dispensed.stock);
                fputs("Change returned: ", stdout);
                print_coinbox_nonzero(&returned_coins);
            } else if (machine.state == STATE_ERROR_LOCK) {
                printf("FAULT (%s): Dispense aborted! Machine locked.\n",
                       machine_error_name(machine.last_error));
                if (returned_total > 0) {
                    fputs("Refunded coins: ", stdout);
                    print_coinbox_nonzero(&returned_coins);
                }
            } else {
                printf("Cannot dispense (%s).\n", machine_error_name(machine.last_error));
                if (machine.last_error == ERR_INSUFFICIENT_CHANGE) {
                    puts("Your balance is intact. You may cancel/refund (option 3).");
                }
            }
        } else if (choice == 3) {
            CoinBox returned_coins;
            int refunded = machine_cancel_refund(&machine, &returned_coins);
            if (refunded > 0) {
                fputs("Refunded exact coins: ", stdout);
                print_coinbox_nonzero(&returned_coins);
            } else {
                puts("No balance to refund.");
            }
        } else {
            puts("Invalid menu option.");
        }
    }

    if (machine.current_balance > 0) {
        CoinBox returned_coins;
        int refunded = machine_cancel_refund(&machine, &returned_coins);
        if (refunded > 0) {
            fputs("Returning remaining balance: ", stdout);
            print_coinbox_nonzero(&returned_coins);
        }
    }

    return 0;
}
