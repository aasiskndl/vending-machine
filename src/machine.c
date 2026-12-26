#include "machine.h"

#include <limits.h>
#include <string.h>

const int VALID_DENOMINATIONS[NUM_DENOMINATIONS] = {
    YEN_10,
    YEN_50,
    YEN_100,
    YEN_500,
    YEN_1000
};

void machine_init(Machine *machine) {
    if (machine == NULL) {
        return;
    }

    memset(machine, 0, sizeof(*machine));
    machine->state = STATE_IDLE;
    machine->last_error = ERR_NONE;
    machine->is_locked = false;

    for (int i = 0; i < NUM_DENOMINATIONS; ++i) {
        machine->coin_box.denominations[i] = VALID_DENOMINATIONS[i];
    }
}

int machine_denomination_index(int amount) {
    for (int i = 0; i < NUM_DENOMINATIONS; ++i) {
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
        case STATE_IDLE:            return "IDLE";
        case STATE_ACCEPTING_COINS: return "ACCEPTING_COINS";
        case STATE_SELECTING_ITEM:  return "SELECTING_ITEM";
        case STATE_DISPENSING:      return "DISPENSING";
        case STATE_REFUNDING:       return "REFUNDING";
        case STATE_ERROR:           return "ERROR";
        default:                    return "UNKNOWN";
    }
}

const char *machine_error_name(MachineError error) {
    switch (error) {
        case ERR_NONE:                  return "ERR_NONE";
        case ERR_INVALID_INPUT:         return "ERR_INVALID_INPUT";
        case ERR_INVALID_COIN:          return "ERR_INVALID_COIN";
        case ERR_OUT_OF_STOCK:          return "ERR_OUT_OF_STOCK";
        case ERR_INSUFFICIENT_FUNDS:    return "ERR_INSUFFICIENT_FUNDS";
        case ERR_EXACT_CHANGE_REQUIRED: return "ERR_EXACT_CHANGE_REQUIRED";
        case ERR_STORAGE_IO:            return "ERR_STORAGE_IO";
        case ERR_HARDWARE_FAULT:        return "ERR_HARDWARE_FAULT";
        default:                        return "UNKNOWN";
    }
}

bool machine_insert_coin(Machine *machine, int amount) {
    if (machine == NULL) {
        return false;
    }

    if (machine->is_locked) {
        machine->last_error = ERR_HARDWARE_FAULT;
        return false;
    }

    int idx = machine_denomination_index(amount);
    if (idx < 0) {
        machine->last_error = ERR_INVALID_COIN;
        return false;
    }

    if (machine->inserted_balance > INT_MAX - amount ||
        machine->coin_box.counts[idx] >= INT_MAX) {
        machine->last_error = ERR_INVALID_INPUT;
        return false;
    }

    machine->inserted_balance += amount;
    machine->coin_box.counts[idx] += 1;
    machine->state = STATE_ACCEPTING_COINS;
    machine->last_error = ERR_NONE;
    return true;
}

int machine_refund(Machine *machine) {
    if (machine == NULL) {
        return 0;
    }

    machine->state = STATE_REFUNDING;
    int refunded = machine->inserted_balance;
    machine->inserted_balance = 0;
    machine->state = machine->is_locked ? STATE_ERROR : STATE_IDLE;
    return refunded;
}
