#include "input.h"
#include "config.h"

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static bool is_ascii_space(char c) {
    return c == ' '  || c == '\t' || c == '\r' ||
           c == '\n' || c == '\v' || c == '\f';
}

static void strip_trailing_cr(char *buf) {
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\r') {
        buf[len - 1] = '\0';
    }
}

static void flush_stdin_line(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
    }
}

InputStatus input_read_line(char *buf, size_t size) {
    if (buf == NULL || size < 2 || size > (size_t)INT_MAX) {
        return INPUT_INVALID;
    }

    if (fgets(buf, (int)size, stdin) == NULL) {
        buf[0] = '\0';
        return INPUT_EOF;
    }

    char *newline = strchr(buf, '\n');
    if (newline != NULL) {
        *newline = '\0';
        if (newline > buf && *(newline - 1) == '\r') {
            *(newline - 1) = '\0';
        }
        return INPUT_OK;
    }

    if (feof(stdin)) {
        strip_trailing_cr(buf);
        return INPUT_OK;
    }

    int ch = getchar();
    if (ch == '\n' || ch == EOF) {
        strip_trailing_cr(buf);
        return INPUT_OK;
    }

    flush_stdin_line();
    buf[0] = '\0';
    return INPUT_OVERFLOW;
}

bool input_parse_int(const char *str, int *out_value) {
    if (str == NULL || out_value == NULL) {
        return false;
    }

    const char *p = str;
    while (is_ascii_space(*p)) {
        ++p;
    }
    if (*p == '\0') {
        return false;
    }

    errno = 0;
    char *endptr = NULL;
    long val = strtol(p, &endptr, 10);

    if (endptr == p || errno == ERANGE) {
        return false;
    }

#if LONG_MAX > INT_MAX || LONG_MIN < INT_MIN
    if (val < (long)INT_MIN || val > (long)INT_MAX) {
        return false;
    }
#endif

    while (is_ascii_space(*endptr)) {
        ++endptr;
    }
    if (*endptr != '\0') {
        return false;
    }

    *out_value = (int)val;
    return true;
}

InputStatus input_read_int(const char *prompt, int *out_value) {
    if (out_value == NULL) {
        return INPUT_INVALID;
    }

    if (prompt != NULL) {
        fputs(prompt, stdout);
        fflush(stdout);
    }

    char buf[INPUT_BUFFER_SIZE];
    InputStatus status = input_read_line(buf, sizeof(buf));
    if (status != INPUT_OK) {
        return status;
    }

    return input_parse_int(buf, out_value) ? INPUT_OK : INPUT_INVALID;
}
