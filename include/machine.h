#ifndef MACHINE_H
#define MACHINE_H

#include <stdbool.h>
#include "types.h"

extern const int VALID_DENOMINATIONS[COIN_TYPES];

void machine_init(VendingMachine *machine);
void machine_load_defaults(VendingMachine *machine);
int machine_denomination_index(int amount);
bool machine_is_valid_denomination(int amount);
const char *machine_state_name(MachineState state);
const char *machine_error_name(ErrorCode error);
const Item *machine_find_item(const VendingMachine *machine, int item_id);
int machine_coinbox_total(const CoinBox *box);

bool machine_insert_money(VendingMachine *machine, int amount);
int machine_cancel_refund(VendingMachine *machine, CoinBox *out_returned_coins);
bool machine_calculate_change(const VendingMachine *machine,
                              int change_amount,
                              CoinBox *out_change);
bool machine_select_and_dispense(VendingMachine *machine,
                                 int item_id,
                                 Item *out_item,
                                 CoinBox *out_change,
                                 int *out_change_total);

bool machine_admin_enter(VendingMachine *machine, int pin, MachineState *out_prev_state);
void machine_admin_exit(VendingMachine *machine, MachineState restore_state);
bool machine_admin_restock_item(VendingMachine *machine, int item_id, int add_qty);
bool machine_admin_refill_coin(VendingMachine *machine, int denom, int add_count);
bool machine_admin_set_coin_count(VendingMachine *machine, int denom, int new_count);
bool machine_admin_toggle_jam(VendingMachine *machine);
void machine_admin_clear_error(VendingMachine *machine, MachineState *restore_state);

#endif /* MACHINE_H */
