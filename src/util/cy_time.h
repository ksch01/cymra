/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>

#ifdef _WIN32

#include <windows.h>

static uint64_t cyGetMonotonicTimeMs() {
    static LARGE_INTEGER frequency = {0};

    if (frequency.QuadPart == 0)
        QueryPerformanceFrequency(&frequency);

    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);

    return counter.QuadPart * 1000ULL / frequency.QuadPart;
}
#else

#include <time.h>
static uint64_t cyGetMonotonicTimeMs() {
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (uint64_t)ts.tv_sec * 1000ULL
         + (uint64_t)ts.tv_nsec / 1000000ULL;
}
#endif
