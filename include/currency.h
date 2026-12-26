#ifndef CURRENCY_H
#define CURRENCY_H

#include <stdbool.h>
#include "config.h"

extern const int VALID_DENOMINATIONS[NUM_DENOMINATIONS];

int currency_denomination_index(int amount);
bool currency_is_valid_denomination(int amount);

#endif /* CURRENCY_H */
