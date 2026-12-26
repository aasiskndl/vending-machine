#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>
#include <stdio.h>

typedef enum {
    INPUT_OK = 0,
    INPUT_INVALID,
    INPUT_OVERFLOW,
    INPUT_EOF
} InputStatus;

InputStatus input_read_line(char *buf, size_t size);
bool input_parse_int(const char *str, int *out_value);
InputStatus input_read_int(const char *prompt, int *out_value);

#endif /* INPUT_H */
