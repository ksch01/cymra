/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>

typedef struct CyString {
    const char* data;
    size_t length;
} CyString;

#define CY_STRING(value) ((CyString){.data = value, .length = sizeof(value) - 1})

static bool cyHttpViewEqualsIgnoreCase(
    const CyString view,
    const char* value
) {
    size_t i = 0;

    for (; i < view.length && value[i] != '\0'; i++) {
        char a = view.data[i];
        char b = value[i];

        if (a >= 'A' && a <= 'Z')
            a += 'a' - 'A';

        if (b >= 'A' && b <= 'Z')
            b += 'a' - 'A';

        if (a != b)
            return false;
    }

    return i == view.length && value[i] == '\0';
}