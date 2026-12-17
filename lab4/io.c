#include "contracts.h"
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <unistd.h>

static int parse(char *line, int args[])
{
    int count = 0;
    while (*line) {
        if (*line == ' ' || *line == '\t' || *line == '\r') {
            ++line;
            continue;
        }
        if (count == 3)
            return -1;
        char *end;
        errno = 0;
        long x = strtol(line, &end, 10);
        if (errno || end == line || x < 0 || x > INT_MAX)
            return -1;
        if (*end && *end != ' ' && *end != '\t' && *end != '\r')
            return -1;
        args[count++] = (int)x;
        line = end;
    }
    return count;
}

static int print_result(long long value, int decimals)
{
    char buf[32];
    int pos = sizeof(buf);
    buf[--pos] = '\n';
    for (int i = 0; i < decimals; ++i) {
        buf[--pos] = '0' + value % 10;
        value /= 10;
    }
    if (decimals)
        buf[--pos] = '.';
    do {
        buf[--pos] = '0' + value % 10;
        value /= 10;
    } while (value);
    ssize_t size = sizeof(buf) - pos;
    return write(1, buf + pos, size) == size ? 0 : -1;
}

int run(Gcd divisor, Pi number, int (*change)(Gcd *, Pi *))
{
    char line[256], c;
    int len = 0, invalid = 0;
    for (;;) {
        ssize_t n = read(0, &c, 1);
        if (n < 0 && errno == EINTR)
            continue;
        if (n < 0)
            return 1;
        if (n && c != '\n') {
            if (len < 255 && c)
                line[len++] = c;
            else
                invalid = 1;
            continue;
        }
        line[len] = 0;
        int a[3];
        int count = invalid ? -1 : parse(line, a);
        len = invalid = 0;
        if (count == 1 && a[0] == 0 && change) {
            if (change(&divisor, &number) < 0)
                return 1;
        } else if (count == 3 && a[0] == 1 && a[1] && a[2]) {
            if (print_result(divisor(a[1], a[2]), 0) < 0)
                return 1;
        } else if (count == 2 && a[0] == 2 && a[1]) {
            long long result = number(a[1]) * 1000000.0 + 0.5;
            if (print_result(result, 6) < 0)
                return 1;
        } else if (count) {
            if (write(2, "Invalid command\n", 16) != 16)
                return 1;
        }
        if (!n)
            return 0;
    }
}
