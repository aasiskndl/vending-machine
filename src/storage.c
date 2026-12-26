#include "storage.h"
#include "input.h"
#include "machine.h"

#include <string.h>
#include <time.h>

static void strip_line_end(char *line) {
    size_t len = strlen(line);
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
        line[--len] = '\0';
    }
}

static int split_csv_fields(char *line, char *fields[], int max_fields) {
    int count = 0;
    char *p = line;

    for (;;) {
        if (count >= max_fields) {
            return max_fields + 1;
        }
        fields[count++] = p;
        char *comma = strchr(p, ',');
        if (comma == NULL) {
            break;
        }
        *comma = '\0';
        p = comma + 1;
    }

    return count;
}

bool storage_format_timestamp(char *buf, size_t size) {
    if (buf == NULL || size == 0) {
        return false;
    }

    time_t now = time(NULL);
    if (now == (time_t)-1) {
        return false;
    }

    struct tm *tm_info = localtime(&now);
    if (tm_info == NULL) {
        return false;
    }

    return strftime(buf, size, "%Y-%m-%d %H:%M:%S", tm_info) > 0;
}

bool storage_file_accessible(const char *path) {
    if (path == NULL) {
        return false;
    }

    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        return false;
    }

    return fclose(fp) == 0;
}

bool storage_load_inventory(const char *path, VendingMachine *machine) {
    if (path == NULL || machine == NULL) {
        return false;
    }

    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        return false;
    }

    Item temp_items[MAX_ITEMS];
    int temp_item_count = 0;
    int temp_coin_counts[COIN_TYPES];
    for (int i = 0; i < COIN_TYPES; ++i) {
        temp_coin_counts[i] = 0;
    }

    char line[128];
    bool ok = true;

    while (fgets(line, (int)sizeof(line), fp) != NULL) {
        if (strchr(line, '\n') == NULL && !feof(fp)) {
            ok = false;
            break;
        }

        strip_line_end(line);
        if (line[0] == '\0') {
            continue;
        }
        if (strcmp(line, "TYPE,ID_OR_DENOM,NAME,PRICE_OR_UNUSED,COUNT_OR_STOCK") == 0) {
            continue;
        }

        char *fields[5];
        if (split_csv_fields(line, fields, 5) != 5) {
            ok = false;
            break;
        }

        if (strcmp(fields[0], "ITEM") == 0) {
            int id = 0;
            int price = 0;
            int stock = 0;
            size_t name_len = strlen(fields[2]);

            if (!input_parse_int(fields[1], &id) ||
                !input_parse_int(fields[3], &price) ||
                !input_parse_int(fields[4], &stock)) {
                ok = false;
                break;
            }
            if (id <= 0 || name_len == 0 || name_len >= ITEM_NAME_LEN ||
                price <= 0 || (price % YEN_10) != 0 || stock < 0 ||
                temp_item_count >= MAX_ITEMS) {
                ok = false;
                break;
            }

            bool duplicate = false;
            for (int i = 0; i < temp_item_count; ++i) {
                if (temp_items[i].id == id) {
                    duplicate = true;
                    break;
                }
            }
            if (duplicate) {
                ok = false;
                break;
            }

            Item *item = &temp_items[temp_item_count++];
            item->id = id;
            memcpy(item->name, fields[2], name_len + 1);
            item->price = price;
            item->stock = stock;
        } else if (strcmp(fields[0], "COIN") == 0) {
            int denom = 0;
            int count = 0;
            if (!input_parse_int(fields[1], &denom) ||
                !input_parse_int(fields[4], &count)) {
                ok = false;
                break;
            }

            int idx = machine_denomination_index(denom);
            if (idx < 0 || count < 0) {
                ok = false;
                break;
            }
            temp_coin_counts[idx] = count;
        } else {
            ok = false;
            break;
        }
    }

    int io_err = ferror(fp);
    int closed = fclose(fp);

    if (!ok || io_err != 0 || closed != 0 || temp_item_count == 0) {
        return false;
    }

    machine->item_count = temp_item_count;
    for (int i = 0; i < temp_item_count; ++i) {
        machine->items[i] = temp_items[i];
    }
    for (int i = 0; i < COIN_TYPES; ++i) {
        machine->permanent_coins.denoms[i] = VALID_DENOMINATIONS[i];
        machine->permanent_coins.counts[i] = temp_coin_counts[i];
    }

    return true;
}

bool storage_save_inventory(const char *path, const VendingMachine *machine) {
    if (path == NULL || machine == NULL) {
        return false;
    }

    char tmp_path[256];
    int path_len = snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path);
    if (path_len < 0 || (size_t)path_len >= sizeof(tmp_path)) {
        return false;
    }

    FILE *fp = fopen(tmp_path, "w");
    if (fp == NULL) {
        return false;
    }

    bool ok = true;
    if (fprintf(fp, "TYPE,ID_OR_DENOM,NAME,PRICE_OR_UNUSED,COUNT_OR_STOCK\n") < 0) {
        ok = false;
    }

    for (int i = 0; ok && i < machine->item_count; ++i) {
        const Item *item = &machine->items[i];
        if (fprintf(fp, "ITEM,%d,%s,%d,%d\n",
                    item->id, item->name, item->price, item->stock) < 0) {
            ok = false;
        }
    }

    for (int i = 0; ok && i < COIN_TYPES; ++i) {
        int denom = machine->permanent_coins.denoms[i];
        int count = machine->permanent_coins.counts[i];
        if (fprintf(fp, "COIN,%d,YEN_%d,0,%d\n", denom, denom, count) < 0) {
            ok = false;
        }
    }

    if (ok && fflush(fp) != 0) {
        ok = false;
    }
    if (ferror(fp) != 0) {
        ok = false;
    }
    if (fclose(fp) != 0) {
        ok = false;
    }

    if (!ok) {
        (void)remove(tmp_path);
        return false;
    }

    if (rename(tmp_path, path) != 0) {
        (void)remove(path);
        if (rename(tmp_path, path) != 0) {
            (void)remove(tmp_path);
            return false;
        }
    }

    return true;
}

bool storage_log_transaction(const char *path, const char *message) {
    if (path == NULL || message == NULL) {
        return false;
    }

    char ts[32];
    const char *stamp = storage_format_timestamp(ts, sizeof(ts)) ? ts : "UNKNOWN_TIME";

    FILE *fp = fopen(path, "a");
    if (fp == NULL) {
        return false;
    }

    int written = fprintf(fp, "[%s] %s\n", stamp, message);
    int err = ferror(fp);
    int closed = fclose(fp);
    return written >= 0 && err == 0 && closed == 0;
}

bool storage_log_error(const char *path, ErrorCode error, MachineState state, const char *detail) {
    if (path == NULL || detail == NULL) {
        return false;
    }

    char ts[32];
    const char *stamp = storage_format_timestamp(ts, sizeof(ts)) ? ts : "UNKNOWN_TIME";

    FILE *fp = fopen(path, "a");
    if (fp == NULL) {
        return false;
    }

    int written = fprintf(fp, "[%s] ERROR | Code: %s | State: %s | Detail: %s\n",
                          stamp, machine_error_name(error), machine_state_name(state), detail);
    int err = ferror(fp);
    int closed = fclose(fp);
    return written >= 0 && err == 0 && closed == 0;
}

bool storage_print_log(const char *path) {
    if (path == NULL) {
        puts("(unable to open log)");
        return false;
    }

    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        puts("(unable to open log)");
        return false;
    }

    char buf[256];
    bool has_lines = false;
    while (fgets(buf, (int)sizeof(buf), fp) != NULL) {
        fputs(buf, stdout);
        has_lines = true;
    }
    if (!has_lines) {
        puts("(empty)");
    }

    int err = ferror(fp);
    int closed = fclose(fp);
    return err == 0 && closed == 0;
}
