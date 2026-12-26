# Manual Edge-Case Test Matrix (`tests/test_cases.md`)

## Build & Run
```powershell
gcc -std=c11 -Wall -Wextra -Werror src/*.c -Iinclude -o vending_machine
.\vending_machine.exe
```

## Hidden Commands
- `88` — Toggle `simulate_jam_next` flag (arms a controlled jam on the next dispense).
- `99` — Enter **Admin Mode** (requires `ADMIN_PIN`: `9999`, accessible even in `STATE_ERROR_LOCK`).
  - Admin option `4` (**Set / Empty Coin Count**) sets a denomination's permanent coin count directly (enter `0` to empty).
  - Admin option `7` (**Clear Error Lock**) resets `STATE_ERROR_LOCK` back to `STATE_IDLE`.

## Required Edge-Case Test Matrix

- [ ] **1. Buffer Overflow Input**
  - **Steps:** At `Select option:`, enter 200 random characters, then press Enter and choose `0` (or `1`).
  - **Expected:** Displays `Error: Input exceeded buffer limit and was safely flushed.`, does not crash, and waits cleanly at the next prompt without skipping input.

- [ ] **2. Invalid Numbers**
  - **Steps:** At `Select option: 1` -> `Insert Yen:`, test `-100`, `0`, `abc`, `99999999999999`, and `12.5` (also try `abc` / `99999999999999` / `12.5` at the menu prompt).
  - **Expected:** Non-integers, overflowed integers, and decimals show `Error: Please enter a valid whole number.`; `-100` and `0` as coin deposits are rejected with `ERR_UNSUPPORTED_DENOM`. Machine stays in its current state with balance unchanged.

- [ ] **3. Unsupported Coin**
  - **Steps:** Select `1` (Insert Money), enter `25`; repeat with `2000`.
  - **Expected:** Both rejected with `Rejected (ERR_UNSUPPORTED_DENOM).`; `current_balance` stays unchanged; entries recorded in `logs/error.log`.

- [ ] **4. Max Balance Cap**
  - **Steps:** Select `1` and insert `1000` six times consecutively.
  - **Expected:** First 5 accepted (`1000` -> `2000` -> `3000` -> `4000` -> `5000 JPY`). 6th rejected with `Rejected (ERR_BALANCE_LIMIT).`; balance remains `5000 JPY` and `ERR_BALANCE_LIMIT` is logged to `logs/error.log`.

- [ ] **5. Cancel Refund**
  - **Steps:** Insert `500`, insert `100`, then select `3` (Cancel / Refund). Check `permanent_coins` in Admin Mode (`99` -> `9999` -> `1`).
  - **Expected:** Returns exact coins `500 JPY x1, 100 JPY x1 (total: 600 JPY)`, balance resets to `0`, state returns to `STATE_IDLE`, `REFUND | Amount: 600` is logged to `logs/transactions.log`, and `permanent_coins` is unchanged.

- [ ] **6. Out of Stock**
  - **Steps:** Buy `Energy Drink` (ID `6`, price `210 JPY`, default stock `3`) three times until stock reaches `0`. Insert `500`, select item `6` again.
  - **Expected:** 4th attempt is rejected with `Cannot dispense (ERR_OUT_OF_STOCK).`; balance remains intact (`500 JPY`), and `ERR_OUT_OF_STOCK` is logged to `logs/error.log`.

- [ ] **7. Insufficient Change Rollback**
  - **Steps:** Enter Admin Mode (`99` -> `9999`), use option `4` to set `10` JPY count to `0` and `50` JPY count to `0`, exit Admin (`0`). Insert `1000` and select `Mineral Water` (ID `3`, price `120 JPY`).
  - **Expected:** Machine refuses the sale with `Cannot dispense (ERR_INSUFFICIENT_CHANGE).`, logs to `logs/error.log`, preserves `current_balance = 1000 JPY` and stock unchanged, and allows cancelling (`3`) to recover the exact `1000 JPY` bill.

- [ ] **8. Jam Lock & Recovery**
  - **Steps:** Enter `88` to arm jam test, insert `500`, select an in-stock item (e.g., `1`). Attempt option `1` (Insert Money) while locked. Enter `99` with wrong PIN `1234`. Enter `99` with `9999`, select `7` (Clear Error Lock), exit Admin (`0`).
  - **Expected:** Dispense aborts with `FAULT (ERR_DISPENSE_JAM)`, refunds `500 JPY x1`, transitions to `STATE_ERROR_LOCK`, logs `ERROR | Code: ERR_DISPENSE_JAM | State: STATE_ERROR_LOCK | Detail: Dispense sensor timeout` to `logs/error.log`. Option `1` is blocked while locked; wrong PIN logs `ERR_INVALID_INPUT` without overwriting `ERR_DISPENSE_JAM` in the lock banner. After Admin clears lock, state returns to `STATE_IDLE`.

- [ ] **9. Persistence Check**
  - **Steps:** Note starting stock and `permanent_coins` in `data/inventory.csv`. Buy 2 items (e.g., `Green Tea` and `Black Coffee`), exit (`0`), restart `.\vending_machine.exe`.
  - **Expected:** Updated stock counts and `permanent_coins` counts match the post-purchase state reloaded from `data/inventory.csv`, and both sales appear in `logs/transactions.log`.
