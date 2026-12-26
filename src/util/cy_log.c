/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#include "util/cy_config.h"
#ifndef CY_NOLOG

#include "cy_log.h"

#include <stdarg.h>

static const char* const CYMRA_LOG_LVL_STR[3] = {
#if CY_LOG_LVL >= 2
    "DBG",
#endif
#if CY_LOG_LVL >= 1
    "WRN",
#endif
    "ERR"
};
static const char* const CYMRA_LOG_LVL_CLR[3] = {
#if CY_LOG_LVL >= 2
    "\033[36m",
#endif
#if CY_LOG_LVL >= 1
    "\033[33m",
#endif
    "\033[31m"
};

void cyLog(const CyLogLevel logLevel, FILE* fd, char* file, const int line, char* format, ...) {
    fputs(CYMRA_LOG_LVL_CLR[logLevel], fd);
    fprintf(fd, "[%-3s] %s:%-4d ", CYMRA_LOG_LVL_STR[logLevel], file, line);

    va_list args;
    va_start(args, format);
    vfprintf(fd, format, args);
    va_end(args);

    fputs("\033[0m", fd);
    fputc('\n', fd);
}

void cyLogN(FILE *fd) {
    fputc('\n', fd);
}

#endif
