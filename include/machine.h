#ifndef MACHINE_H
#define MACHINE_H

#include <stdbool.h>
#include "types.h"

extern const int VALID_DENOMINATIONS[NUM_DENOMINATIONS];

void machine_init(Machine *machine);
int machine_denomination_index(int amount);
bool machine_is_valid_denomination(int amount);
const char *machine_state_name(MachineState state);
const char *machine_error_name(MachineError error);
bool machine_insert_coin(Machine *machine, int amount);
int machine_refund(Machine *machine);

#endif /* MACHINE_H */
