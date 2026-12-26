#ifndef STORAGE_H
#define STORAGE_H

#include <stdbool.h>
#include <stdio.h>
#include "types.h"

#define DATA_INVENTORY_PATH   "data/inventory.csv"
#define LOG_TRANSACTIONS_PATH "logs/transactions.log"
#define LOG_ERROR_PATH        "logs/error.log"

bool storage_format_timestamp(char *buf, size_t size);
bool storage_file_accessible(const char *path);
bool storage_load_inventory(const char *path, VendingMachine *machine);
bool storage_save_inventory(const char *path, const VendingMachine *machine);
bool storage_log_transaction(const char *path, const char *message);
bool storage_log_error(const char *path, ErrorCode error, MachineState state, const char *detail);
bool storage_print_log(const char *path);

#endif /* STORAGE_H */
