# Automated Vending Machine Controller (Pure C)

A modular, fail-safe vending machine control system written in standard C11 using fixed-size memory, integer Japanese Yen currency, safe `fgets` + `strtol` input parsing, and timestamped file logging.

## Engineering Constraints
- **Language:** Standard C (C11) only; no external libraries.
- **Allowed Headers:** `stdio.h`, `stdlib.h`, `string.h`, `stdbool.h`, `time.h`, `errno.h`, `limits.h`.
- **Memory Policy:** Fixed-size arrays (`#define`) only — no dynamic heap allocation.
- **Currency Policy:** Integer Japanese Yen (`int`): `10`, `50`, `100`, `500`, `1000`.
- **Input Safety Policy:** Bounded `fgets()` reads with excess-line flushing and `strtol()` parsing with `errno`, `endptr`, and `int` range checks.

## Project Structure
```text
vending-machine-c/
├── include/
│   ├── types.h          # Enums (states, errors) and structs (Item, CoinBox, Machine)
│   ├── input.h          # Safe bounded input reading & integer validation
│   ├── machine.h        # Core state machine, coin logic, dispense, refund
│   └── storage.h        # Inventory CSV load/save, transaction log, error log
├── src/
│   ├── main.c           # Main event loop & menu dispatch
│   ├── input.c          # fgets + strtol safe input utilities
│   ├── machine.c        # FSM transitions, change algorithm, admin operations
│   └── storage.c        # File I/O with atomic/safe error checks
├── data/
│   └── inventory.csv    # Saved item catalog, prices, stock, and coin counts
├── logs/
│   ├── transactions.log # Timestamped sales and refunds
│   └── error.log        # Timestamped fault codes and machine lock events
├── tests/
│   └── test_cases.md    # Manual edge-case verification checklist
└── README.md
```

## Build
```bash
gcc -std=c11 -Wall -Wextra -Werror src/*.c -Iinclude -o vending_machine
```

## Run
```bash
./vending_machine
```
