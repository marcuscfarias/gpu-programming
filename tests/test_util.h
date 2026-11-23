#ifndef TEST_UTIL_H
#define TEST_UTIL_H

#include <stdio.h>

static int test_failures = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, \
                    #cond);                                                  \
            test_failures++;                                                 \
        }                                                                    \
    } while (0)

#define TEST_MAIN_END()                                                      \
    do {                                                                     \
        if (test_failures) {                                                 \
            fprintf(stderr, "%s: %d check(s) failed\n", __FILE__,            \
                    test_failures);                                          \
            return 1;                                                        \
        }                                                                    \
        printf("%s: OK\n", __FILE__);                                        \
        return 0;                                                            \
    } while (0)

#endif
