#include "machine.h"
#include "storage.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

const int VALID_DENOMINATIONS[COIN_TYPES] = {
    YEN_1000,
    YEN_500,
    YEN_100,
    YEN_50,
    YEN_10
};

static Item *find_mutable_item(VendingMachine *machine, int item_id) {
    if (machine == NULL) {
        return NULL;
    }

    for (int i = 0; i < machine->item_count; ++i) {
        if (machine->items[i].id == item_id) {
            return &machine->items[i];
        }
    }
    return NULL;
}

static void zero_coinbox_counts(CoinBox *box) {
    for (int i = 0; i < COIN_TYPES; ++i) {
        box->denoms[i] = VALID_DENOMINATIONS[i];
        box->counts[i] = 0;
    }
}

void machine_init(VendingMachine *machine) {
    if (machine == NULL) {
        return;
    }

    memset(machine, 0, sizeof(*machine));
    machine->state = STATE_IDLE;
    machine->last_error = ERR_NONE;
    machine->simulate_jam_next = false;

    zero_coinbox_counts(&machine->permanent_coins);
    zero_coinbox_counts(&machine->inserted_coins);
}

void machine_load_defaults(VendingMachine *machine) {
    if (machine == NULL) {
        return;
    }

    static const Item default_items[6] = {
        { 1, "Green Tea",     150, 5 },
        { 2, "Black Coffee",  130, 5 },
        { 3, "Mineral Water", 120, 8 },
        { 4, "Orange Juice",  160, 4 },
        { 5, "Cola",          140, 6 },
        { 6, "Energy Drink",  210, 3 }
    };
    static const int default_counts[COIN_TYPES] = { 2, 4, 10, 10, 20 };

    machine->item_count = 6;
    for (int i = 0; i < 6; ++i) {
        machine->items[i] = default_items[i];
    }
    for (int i = 0; i < COIN_TYPES; ++i) {
        machine->permanent_coins.denoms[i] = VALID_DENOMINATIONS[i];
        machine->permanent_coins.counts[i] = default_counts[i];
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
        case STATE_IDLE:             return "STATE_IDLE";
        case STATE_ACCEPTING_MONEY:  return "STATE_ACCEPTING_MONEY";
        case STATE_DISPENSING:       return "STATE_DISPENSING";
        case STATE_RETURNING_CHANGE: return "STATE_RETURNING_CHANGE";
        case STATE_ERROR_LOCK:       return "STATE_ERROR_LOCK";
        case STATE_ADMIN_MODE:       return "STATE_ADMIN_MODE";
        default:                     return "STATE_UNKNOWN";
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

const Item *machine_find_item(const VendingMachine *machine, int item_id) {
    if (machine == NULL) {
        return NULL;
    }

    for (int i = 0; i < machine->item_count; ++i) {
        if (machine->items[i].id == item_id) {
            return &machine->items[i];
        }
    }
    return NULL;
}

int machine_coinbox_total(const CoinBox *box) {
    if (box == NULL) {
        return 0;
    }

    int total = 0;
    for (int i = 0; i < COIN_TYPES; ++i) {
        if (box->counts[i] > 0 && box->denoms[i] > 0 &&
            box->counts[i] <= (INT_MAX - total) / box->denoms[i]) {
            total += box->denoms[i] * box->counts[i];
        }
    }
    return total;
}

bool machine_insert_money(VendingMachine *machine, int amount) {
    if (machine == NULL) {
        return false;
    }

    if (machine->state == STATE_ERROR_LOCK) {
        if (machine->last_error == ERR_NONE) {
            machine->last_error = ERR_DISPENSE_JAM;
        }
        (void)storage_log_error(LOG_ERROR_PATH,
                                machine->last_error,
                                machine->state,
                                "Coin insert blocked during STATE_ERROR_LOCK");
        return false;
    }

    if (machine->state != STATE_IDLE && machine->state != STATE_ACCEPTING_MONEY) {
        machine->last_error = ERR_INVALID_INPUT;
        return false;
    }

    int idx = machine_denomination_index(amount);
    if (idx < 0) {
        machine->last_error = ERR_UNSUPPORTED_DENOM;
        (void)storage_log_error(LOG_ERROR_PATH,
                                ERR_UNSUPPORTED_DENOM,
                                machine->state,
                                "Unsupported denomination inserted");
        return false;
    }

    if (amount > MAX_BALANCE - machine->current_balance) {
        machine->last_error = ERR_BALANCE_LIMIT;
        (void)storage_log_error(LOG_ERROR_PATH,
                                ERR_BALANCE_LIMIT,
                                machine->state,
                                "Deposit would exceed MAX_BALANCE");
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

int machine_cancel_refund(VendingMachine *machine, CoinBox *out_returned_coins) {
    if (machine == NULL) {
        return 0;
    }

    if (out_returned_coins != NULL) {
        *out_returned_coins = machine->inserted_coins;
    }

    machine->state = STATE_RETURNING_CHANGE;
    int refunded = machine->current_balance;
    machine->current_balance = 0;
    zero_coinbox_counts(&machine->inserted_coins);
    machine->state = STATE_IDLE;
    machine->last_error = ERR_NONE;

    if (refunded > 0) {
        char msg[96];
        int n = snprintf(msg, sizeof(msg), "REFUND | Amount: %d", refunded);
        if (n >= 0 && (size_t)n < sizeof(msg)) {
            (void)storage_log_transaction(LOG_TRANSACTIONS_PATH, msg);
        }
    }

    return refunded;
}

bool machine_calculate_change(const VendingMachine *machine,
                              int change_amount,
                              CoinBox *out_change) {
    if (machine == NULL || change_amount < 0) {
        return false;
    }

    CoinBox result;
    zero_coinbox_counts(&result);
    int remaining = change_amount;

    for (int i = 0; i < COIN_TYPES; ++i) {
        int denom = VALID_DENOMINATIONS[i];
        int perm = machine->permanent_coins.counts[i];
        int ins = machine->inserted_coins.counts[i];
        int available = (ins > INT_MAX - perm) ? INT_MAX : (perm + ins);

        int need = remaining / denom;
        int take = (need < available) ? need : available;
        result.counts[i] = take;
        remaining -= take * denom;
    }

    if (remaining != 0) {
        return false;
    }

    if (out_change != NULL) {
        *out_change = result;
    }
    return true;
}

bool machine_select_and_dispense(VendingMachine *machine,
                                 int item_id,
                                 Item *out_item,
                                 CoinBox *out_change,
                                 int *out_change_total) {
    if (machine == NULL) {
        return false;
    }

    if (machine->state == STATE_ERROR_LOCK) {
        (void)storage_log_error(LOG_ERROR_PATH,
                                machine->last_error,
                                machine->state,
                                "Purchase blocked during STATE_ERROR_LOCK");
        return false;
    }

    Item *item = find_mutable_item(machine, item_id);
    if (item == NULL) {
        machine->last_error = ERR_INVALID_INPUT;
        return false;
    }

    if (item->stock <= 0) {
        machine->last_error = ERR_OUT_OF_STOCK;
        (void)storage_log_error(LOG_ERROR_PATH,
                                ERR_OUT_OF_STOCK,
                                machine->state,
                                "Selected item is out of stock");
        return false;
    }

    if (machine->current_balance < item->price) {
        machine->last_error = ERR_INSUFFICIENT_FUNDS;
        return false;
    }

    machine->state = STATE_DISPENSING;
    int change_due = machine->current_balance - item->price;
    CoinBox change_coins;
    zero_coinbox_counts(&change_coins);

    if (!machine_calculate_change(machine, change_due, &change_coins)) {
        machine->last_error = ERR_INSUFFICIENT_CHANGE;
        machine->state = STATE_ACCEPTING_MONEY;
        (void)storage_log_error(LOG_ERROR_PATH,
                                ERR_INSUFFICIENT_CHANGE,
                                machine->state,
                                "Exact change unavailable; dispense aborted");
        return false;
    }

    if (machine->simulate_jam_next) {
        machine->simulate_jam_next = false;
        int refunded = machine->current_balance;
        if (out_change != NULL) {
            *out_change = machine->inserted_coins;
        }
        if (out_change_total != NULL) {
            *out_change_total = refunded;
        }

        machine->current_balance = 0;
        zero_coinbox_counts(&machine->inserted_coins);
        machine->state = STATE_ERROR_LOCK;
        machine->last_error = ERR_DISPENSE_JAM;

        (void)storage_log_error(LOG_ERROR_PATH,
                                ERR_DISPENSE_JAM,
                                machine->state,
                                "Dispense sensor timeout");
        if (refunded > 0) {
            char msg[96];
            int n = snprintf(msg, sizeof(msg), "REFUND_JAM | Amount: %d", refunded);
            if (n >= 0 && (size_t)n < sizeof(msg)) {
                (void)storage_log_transaction(LOG_TRANSACTIONS_PATH, msg);
            }
        }
        return false;
    }

    for (int i = 0; i < COIN_TYPES; ++i) {
        int ins = machine->inserted_coins.counts[i];
        int perm = machine->permanent_coins.counts[i];
        if (ins <= INT_MAX - perm) {
            machine->permanent_coins.counts[i] = perm + ins;
        }
    }
    zero_coinbox_counts(&machine->inserted_coins);

    machine->state = STATE_RETURNING_CHANGE;
    for (int i = 0; i < COIN_TYPES; ++i) {
        machine->permanent_coins.counts[i] -= change_coins.counts[i];
    }

    item->stock -= 1;
    int paid = machine->current_balance;
    machine->current_balance = 0;

    if (out_item != NULL) {
        *out_item = *item;
    }
    if (out_change != NULL) {
        *out_change = change_coins;
    }
    if (out_change_total != NULL) {
        *out_change_total = change_due;
    }

    machine->state = STATE_IDLE;
    machine->last_error = ERR_NONE;

    if (!storage_save_inventory(DATA_INVENTORY_PATH, machine)) {
        machine->last_error = ERR_STORAGE_IO;
        (void)storage_log_error(LOG_ERROR_PATH,
                                ERR_STORAGE_IO,
                                machine->state,
                                "Failed to save inventory after dispense");
    }

    char msg[160];
    int n = snprintf(msg, sizeof(msg),
                     "SALE | Item: %s | Price: %d | Paid: %d | Change: %d",
                     item->name, item->price, paid, change_due);
    if (n >= 0 && (size_t)n < sizeof(msg)) {
        (void)storage_log_transaction(LOG_TRANSACTIONS_PATH, msg);
    }

    return true;
}

bool machine_admin_enter(VendingMachine *machine, int pin, MachineState *out_prev_state) {
    if (machine == NULL) {
        return false;
    }

    if (pin != ADMIN_PIN) {
        if (machine->state != STATE_ERROR_LOCK) {
            machine->last_error = ERR_INVALID_INPUT;
        }
        (void)storage_log_error(LOG_ERROR_PATH,
                                ERR_INVALID_INPUT,
                                machine->state,
                                "Failed Admin PIN attempt");
        return false;
    }

    if (out_prev_state != NULL) {
        *out_prev_state = machine->state;
    }
    machine->state = STATE_ADMIN_MODE;
    return true;
}

void machine_admin_exit(VendingMachine *machine, MachineState restore_state) {
    if (machine == NULL) {
        return;
    }

    machine->state = restore_state;
}

bool machine_admin_restock_item(VendingMachine *machine, int item_id, int add_qty) {
    if (machine == NULL || machine->state != STATE_ADMIN_MODE || add_qty <= 0) {
        return false;
    }

    Item *item = find_mutable_item(machine, item_id);
    if (item == NULL || item->stock > INT_MAX - add_qty) {
        machine->last_error = ERR_INVALID_INPUT;
        return false;
    }

    item->stock += add_qty;
    if (!storage_save_inventory(DATA_INVENTORY_PATH, machine)) {
        machine->last_error = ERR_STORAGE_IO;
        (void)storage_log_error(LOG_ERROR_PATH,
                                ERR_STORAGE_IO,
                                machine->state,
                                "Failed to save inventory after restock");
        return false;
    }

    char msg[160];
    int n = snprintf(msg, sizeof(msg),
                     "ADMIN_RESTOCK | Item: %s | Added: %d | Stock: %d",
                     item->name, add_qty, item->stock);
    if (n >= 0 && (size_t)n < sizeof(msg)) {
        (void)storage_log_transaction(LOG_TRANSACTIONS_PATH, msg);
    }

    return true;
}

bool machine_admin_refill_coin(VendingMachine *machine, int denom, int add_count) {
    if (machine == NULL || machine->state != STATE_ADMIN_MODE || add_count <= 0) {
        return false;
    }

    int idx = machine_denomination_index(denom);
    if (idx < 0 || machine->permanent_coins.counts[idx] > INT_MAX - add_count) {
        machine->last_error = ERR_UNSUPPORTED_DENOM;
        return false;
    }

    machine->permanent_coins.counts[idx] += add_count;
    if (!storage_save_inventory(DATA_INVENTORY_PATH, machine)) {
        machine->last_error = ERR_STORAGE_IO;
        (void)storage_log_error(LOG_ERROR_PATH,
                                ERR_STORAGE_IO,
                                machine->state,
                                "Failed to save inventory after coin refill");
        return false;
    }

    char msg[128];
    int n = snprintf(msg, sizeof(msg),
                     "ADMIN_REFILL_COIN | Denom: %d | Added: %d | Count: %d",
                     denom, add_count, machine->permanent_coins.counts[idx]);
    if (n >= 0 && (size_t)n < sizeof(msg)) {
        (void)storage_log_transaction(LOG_TRANSACTIONS_PATH, msg);
    }

    return true;
}

bool machine_admin_set_coin_count(VendingMachine *machine, int denom, int new_count) {
    if (machine == NULL || machine->state != STATE_ADMIN_MODE) {
        return false;
    }

    int idx = machine_denomination_index(denom);
    if (idx < 0) {
        machine->last_error = ERR_UNSUPPORTED_DENOM;
        return false;
    }
    if (new_count < 0) {
        machine->last_error = ERR_INVALID_INPUT;
        return false;
    }

    machine->permanent_coins.counts[idx] = new_count;
    if (!storage_save_inventory(DATA_INVENTORY_PATH, machine)) {
        machine->last_error = ERR_STORAGE_IO;
        (void)storage_log_error(LOG_ERROR_PATH,
                                ERR_STORAGE_IO,
                                machine->state,
                                "Failed to save inventory after setting coin count");
        return false;
    }

    char msg[128];
    int n = snprintf(msg, sizeof(msg),
                     "ADMIN_SET_COIN | Denom: %d | Count: %d",
                     denom, new_count);
    if (n >= 0 && (size_t)n < sizeof(msg)) {
        (void)storage_log_transaction(LOG_TRANSACTIONS_PATH, msg);
    }

    return true;
}

bool machine_admin_toggle_jam(VendingMachine *machine) {
    if (machine == NULL) {
        return false;
    }

    machine->simulate_jam_next = !machine->simulate_jam_next;
    return machine->simulate_jam_next;
}

void machine_admin_clear_error(VendingMachine *machine, MachineState *restore_state) {
    if (machine == NULL) {
        return;
    }

    machine->last_error = ERR_NONE;
    if (restore_state != NULL) {
        *restore_state = (machine->current_balance > 0) ? STATE_ACCEPTING_MONEY : STATE_IDLE;
    }
    (void)storage_log_error(LOG_ERROR_PATH, ERR_NONE, machine->state, "Admin cleared error lock");
}
