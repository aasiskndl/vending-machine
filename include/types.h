#ifndef TYPES_H
#define TYPES_H

#include <stdbool.h>

#define INPUT_BUFFER_SIZE 64
#define ITEM_NAME_LEN     32
#define MAX_ITEMS         8
#define COIN_TYPES        5
#define MAX_BALANCE       5000
#define ADMIN_PIN         9999

#define YEN_1000 1000
#define YEN_500  500
#define YEN_100  100
#define YEN_50   50
#define YEN_10   10

typedef enum {
    STATE_IDLE = 0,
    STATE_ACCEPTING_MONEY,
    STATE_DISPENSING,
    STATE_RETURNING_CHANGE,
    STATE_ERROR_LOCK,
    STATE_ADMIN_MODE
} MachineState;

typedef enum {
    ERR_NONE = 0,
    ERR_INVALID_INPUT,
    ERR_UNSUPPORTED_DENOM,
    ERR_BALANCE_LIMIT,
    ERR_OUT_OF_STOCK,
    ERR_INSUFFICIENT_FUNDS,
    ERR_INSUFFICIENT_CHANGE,
    ERR_DISPENSE_JAM,
    ERR_STORAGE_IO
} ErrorCode;

typedef struct {
    int id;
    char name[ITEM_NAME_LEN];
    int price;
    int stock;
} Item;

typedef struct {
    int denoms[COIN_TYPES];
    int counts[COIN_TYPES];
} CoinBox;

typedef struct {
    MachineState state;
    ErrorCode last_error;
    Item items[MAX_ITEMS];
    int item_count;
    CoinBox permanent_coins;
    CoinBox inserted_coins;
    int current_balance;
    bool simulate_jam_next;
} VendingMachine;

#endif /* TYPES_H */
