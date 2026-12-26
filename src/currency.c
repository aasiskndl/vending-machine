#include "currency.h"

const int VALID_DENOMINATIONS[NUM_DENOMINATIONS] = {
    YEN_10,
    YEN_50,
    YEN_100,
    YEN_500,
    YEN_1000
};

int currency_denomination_index(int amount) {
    for (int i = 0; i < NUM_DENOMINATIONS; ++i) {
        if (VALID_DENOMINATIONS[i] == amount) {
            return i;
        }
    }
    return -1;
}

bool currency_is_valid_denomination(int amount) {
    return currency_denomination_index(amount) >= 0;
}
