#ifndef MACHINE_H
#define MACHINE_H

#include <stdbool.h>
#include "types.h"

extern const int VALID_DENOMINATIONS[COIN_TYPES];

void machine_init(VendingMachine *machine);
int machine_denomination_index(int amount);
bool machine_is_valid_denomination(int amount);
const char *machine_state_name(MachineState state);
const char *machine_error_name(ErrorCode error);
bool machine_insert_coin(VendingMachine *machine, int amount);
int machine_refund(VendingMachine *machine);

#endif /* MACHINE_H */
