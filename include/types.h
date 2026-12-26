#ifndef TYPES_H
#define TYPES_H

#include <stdbool.h>

#define INPUT_BUFFER_SIZE 64
#define NUM_DENOMINATIONS 5
#define MAX_ITEMS         10
#define MAX_NAME_LEN      32

#define YEN_10   10
#define YEN_50   50
#define YEN_100  100
#define YEN_500  500
#define YEN_1000 1000

typedef enum {
    STATE_IDLE = 0,
    STATE_ACCEPTING_COINS,
    STATE_SELECTING_ITEM,
    STATE_DISPENSING,
    STATE_REFUNDING,
    STATE_ERROR
} MachineState;

typedef enum {
    ERR_NONE = 0,
    ERR_INVALID_INPUT,
    ERR_INVALID_COIN,
    ERR_OUT_OF_STOCK,
    ERR_INSUFFICIENT_FUNDS,
    ERR_EXACT_CHANGE_REQUIRED,
    ERR_STORAGE_IO,
    ERR_HARDWARE_FAULT
} MachineError;

typedef struct {
    int id;
    char name[MAX_NAME_LEN];
    int price;
    int stock;
} Item;

typedef struct {
    int denominations[NUM_DENOMINATIONS];
    int counts[NUM_DENOMINATIONS];
} CoinBox;

typedef struct {
    MachineState state;
    MachineError last_error;
    int inserted_balance;
    int item_count;
    Item items[MAX_ITEMS];
    CoinBox coin_box;
    bool is_locked;
} Machine;

#endif /* TYPES_H */
