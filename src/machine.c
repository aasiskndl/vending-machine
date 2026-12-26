#include "machine.h"

#include <limits.h>
#include <string.h>

const int VALID_DENOMINATIONS[COIN_TYPES] = {
    YEN_1000,
    YEN_500,
    YEN_100,
    YEN_50,
    YEN_10
};

void machine_init(VendingMachine *machine) {
    if (machine == NULL) {
        return;
    }

    memset(machine, 0, sizeof(*machine));
    machine->state = STATE_IDLE;
    machine->last_error = ERR_NONE;
    machine->simulate_jam_next = false;

    for (int i = 0; i < COIN_TYPES; ++i) {
        machine->permanent_coins.denoms[i] = VALID_DENOMINATIONS[i];
        machine->inserted_coins.denoms[i] = VALID_DENOMINATIONS[i];
    }
}

int machine_denomination_index(int amount) {
    for (int i = 0; i < COIN_TYPES; ++i) {
        if (VALID_DENOMINATIONS[i] == amount) {
            return i;
        }
    }
    return -1;
}

bool machine_is_valid_denomination(int amount) {
    return machine_denomination_index(amount) >= 0;
}

const char *machine_state_name(MachineState state) {
    switch (state) {
        case STATE_IDLE:             return "IDLE";
        case STATE_ACCEPTING_MONEY:  return "ACCEPTING_MONEY";
        case STATE_DISPENSING:       return "DISPENSING";
        case STATE_RETURNING_CHANGE: return "RETURNING_CHANGE";
        case STATE_ERROR_LOCK:       return "ERROR_LOCK";
        case STATE_ADMIN_MODE:       return "ADMIN_MODE";
        default:                     return "UNKNOWN";
    }
}

const char *machine_error_name(ErrorCode error) {
    switch (error) {
        case ERR_NONE:                return "ERR_NONE";
        case ERR_INVALID_INPUT:       return "ERR_INVALID_INPUT";
        case ERR_UNSUPPORTED_DENOM:   return "ERR_UNSUPPORTED_DENOM";
        case ERR_BALANCE_LIMIT:       return "ERR_BALANCE_LIMIT";
        case ERR_OUT_OF_STOCK:        return "ERR_OUT_OF_STOCK";
        case ERR_INSUFFICIENT_FUNDS:  return "ERR_INSUFFICIENT_FUNDS";
        case ERR_INSUFFICIENT_CHANGE: return "ERR_INSUFFICIENT_CHANGE";
        case ERR_DISPENSE_JAM:        return "ERR_DISPENSE_JAM";
        case ERR_STORAGE_IO:          return "ERR_STORAGE_IO";
        default:                      return "UNKNOWN";
    }
}

bool machine_insert_coin(VendingMachine *machine, int amount) {
    if (machine == NULL) {
        return false;
    }

    if (machine->state == STATE_ERROR_LOCK) {
        if (machine->last_error == ERR_NONE) {
            machine->last_error = ERR_DISPENSE_JAM;
        }
        return false;
    }

    int idx = machine_denomination_index(amount);
    if (idx < 0) {
        machine->last_error = ERR_UNSUPPORTED_DENOM;
        return false;
    }

    if (amount > MAX_BALANCE - machine->current_balance) {
        machine->last_error = ERR_BALANCE_LIMIT;
        return false;
    }

    if (machine->inserted_coins.counts[idx] >= INT_MAX) {
        machine->last_error = ERR_INVALID_INPUT;
        return false;
    }

    machine->current_balance += amount;
    machine->inserted_coins.counts[idx] += 1;
    machine->state = STATE_ACCEPTING_MONEY;
    machine->last_error = ERR_NONE;
    return true;
}

int machine_refund(VendingMachine *machine) {
    if (machine == NULL) {
        return 0;
    }

    machine->state = STATE_RETURNING_CHANGE;
    int refunded = machine->current_balance;
    machine->current_balance = 0;

    for (int i = 0; i < COIN_TYPES; ++i) {
        machine->inserted_coins.counts[i] = 0;
    }

    machine->state = STATE_IDLE;
    machine->last_error = ERR_NONE;
    return refunded;
}
