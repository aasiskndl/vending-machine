#include "storage.h"
#include "machine.h"

#include <time.h>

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

bool storage_log_error(const char *path, MachineError error, const char *detail) {
    if (path == NULL || detail == NULL) {
        return false;
    }

    char ts[32];
    const char *stamp = storage_format_timestamp(ts, sizeof(ts)) ? ts : "UNKNOWN_TIME";

    FILE *fp = fopen(path, "a");
    if (fp == NULL) {
        return false;
    }

    int written = fprintf(fp, "[%s] [%s] %s\n", stamp, machine_error_name(error), detail);
    int err = ferror(fp);
    int closed = fclose(fp);
    return written >= 0 && err == 0 && closed == 0;
}
