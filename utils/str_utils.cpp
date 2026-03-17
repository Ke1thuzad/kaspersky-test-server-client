#include "../client/client.h"

bool is_digit(char x) {
    return x >= '0' && x <= '9';
}

int safe_int_parse(const char *in) {
    if (!in)
        return -1;

    int i = 0;
    int out = 0;

    while (in[i] != '\0') {
        if (!is_digit(in[i])) {
            return -1;
        }

        out *= 10;
        out += in[i] - '0';

        ++i;
    }

    return out;
}