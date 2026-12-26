/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#pragma once
#include <stdio.h>
#include "util/cy_config.h"

#ifdef CY_NOLOG
#define LOG_D(...)
#define LOG_W(...)
#define LOG_E(...)
#define LOG_N
#else

typedef enum CyLogLevel {
#if CY_LOG_LVL >= 2
    CY_LOG_LVL_DBG = 0,
#endif
#if CY_LOG_LVL >= 1
    CY_LOG_LVL_WRN = 1,
#endif
    CY_LOG_LVL_ERR = 2
} CyLogLevel;

#if CY_LOG_LVL >= 2
#define LOG_D(...) cyLog(CY_LOG_LVL_DBG, stdout, __FILE__, __LINE__, __VA_ARGS__)
#else
#define LOG_D(...)
#endif

#if CY_LOG_LVL >= 1
#define LOG_W(...) cyLog(CY_LOG_LVL_WRN, stdout, __FILE__, __LINE__, __VA_ARGS__)
#else
#define LOG_W(...)
#endif

#define LOG_E(...) cyLog(CY_LOG_LVL_ERR, stderr, __FILE__, __LINE__, __VA_ARGS__)
#define LOG_N cyLogN(stdout)

void cyLog(CyLogLevel logLevel, FILE* fd, char* file, int line, char* format, ...);
void cyLogN(FILE* fd);

#endif
