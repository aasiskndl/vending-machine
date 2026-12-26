# Manual Test Cases (Sections 1 & 2)

## Project Structure & Static Constraints
- [ ] All files match the Section 2 layout under `include/`, `src/`, `data/`, `logs/`, `tests/`, and `README.md`.
- [ ] Code compiles cleanly with zero warnings using `gcc -std=c11 -Wall -Wextra -Werror src/*.c -Iinclude -o vending_machine`.
- [ ] Only allowed standard headers are included (`stdio.h`, `stdlib.h`, `string.h`, `stdbool.h`, `time.h`, `errno.h`, `limits.h`).
- [ ] No dynamic memory allocation, floating-point money types, or unsafe input functions (`scanf`, `gets`, `atoi`) are used.

## Safe Input Handling
- [ ] Non-numeric input (e.g., `abc`, `100x`, `10.5`) is rejected without crashing or infinite looping.
- [ ] Empty or whitespace-only input is rejected cleanly.
- [ ] Input longer than `INPUT_BUFFER_SIZE - 1` (63) characters triggers overflow handling and flushes remaining input safely.
- [ ] Out-of-range integers (beyond `INT_MIN` / `INT_MAX`) are rejected cleanly.
- [ ] Sending `EOF` exits cleanly and refunds any inserted balance.

## Coin Validation & Basic Machine Operations
- [ ] Valid Yen denominations (`10`, `50`, `100`, `500`, `1000`) are accepted and update `inserted_balance` and state (`ACCEPTING_COINS`).
- [ ] Invalid denominations (e.g., `1`, `5`, `20`, `200`, `-100`, `0`) are rejected with `ERR_INVALID_COIN` and logged to `logs/error.log`.
- [ ] Selecting **Refund Balance** resets `inserted_balance` to `0`, returns state to `IDLE`, and logs a timestamped `REFUND` entry to `logs/transactions.log` when balance > 0.
- [ ] Exiting with a non-zero balance returns the remaining balance and logs `REFUND`.

## Storage & Logs
- [ ] Startup reports whether `data/inventory.csv` is accessible without crashing if missing.
- [ ] `logs/transactions.log` appends timestamped entries cleanly.
- [ ] `logs/error.log` appends timestamped entries with error code names cleanly.
