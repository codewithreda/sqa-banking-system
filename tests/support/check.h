#ifndef CHECK_H
#define CHECK_H

#include <stdbool.h>
#include <stdio.h>

/* Every C test file includes this. One printed line is one check. */

static int check_failures = 0;

static void check(bool condition, const char *id, const char *detail)
{
    printf("%s %s: ", condition ? "PASS" : "FAIL", id);
    for (const char *c = detail; *c != '\0'; c++) {
        putchar((unsigned char)*c < 0x20 ? '?' : *c);
    }
    putchar('\n');
    if (!condition) {
        check_failures++;
    }
}

static int check_result(void)
{
    return check_failures == 0 ? 0 : 1;
}

#endif
