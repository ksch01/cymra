/*
 * Cymra Engine
 * Copyright (c) 2026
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
    ZETA_LOG_LVL_DBG = 0,
    ZETA_LOG_LVL_WRN = 1,
    ZETA_LOG_LVL_ERR = 2,
} CyLogLevel;

#define LOG_D(...) zetaLog(ZETA_LOG_LVL_DBG, stdout, __FILE__, __LINE__, __VA_ARGS__)
#define LOG_W(...) zetaLog(ZETA_LOG_LVL_WRN, stdout, __FILE__, __LINE__, __VA_ARGS__)
#define LOG_E(...) zetaLog(ZETA_LOG_LVL_ERR, stderr, __FILE__, __LINE__, __VA_ARGS__)
#define LOG_N zetaLogN(stdout)

void zetaLog(CyLogLevel logLevel, FILE* fd, char* file, int line, char* format, ...);
void zetaLogN(FILE* fd);
#endif
