/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#pragma once
#include <stdio.h>

static unsigned int testsRun;
static unsigned int testsFailed;

#define CHECK(condition)                                      \
    do {                                                      \
        if (!(condition)) {                                   \
            printf("    FAILED: %s (line %d)\n",              \
                   #condition, __LINE__);                     \
            return false;                                     \
        }                                                     \
    } while (0)

#define TEST(name)                                            \
    do {                                                      \
        printf("[TEST] %s\n", #name);                         \
        if (test_##name()) {                                  \
            printf("    PASSED\n");                           \
        } else {                                              \
            ++testsFailed;                                    \
        }                                                     \
        ++testsRun;                                           \
    } while (0)

static void printTestResults() {
    printf("\nTests: %d, Failed: %d\n", testsRun, testsFailed);
}