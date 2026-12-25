/*
 * Cymra Engine
 * Copyright (c) 2026
 */

#include "cy_log.h"

#include <stdarg.h>

static const char* const CYMRA_LOG_LVL_STR[3] = {"DBG", "WRN", "ERR"};
static const char* const CYMRA_LOG_LVL_CLR[3] = {"\033[36m", "\033[33m", "\033[31m"};

void zetaLog(const CyLogLevel logLevel, FILE* fd, char* file, const int line, char* format, ...) {
    fputs(CYMRA_LOG_LVL_CLR[logLevel], fd);
    fprintf(fd, "[%-3s] %s:%-4d ", CYMRA_LOG_LVL_STR[logLevel], file, line);

    va_list args;
    va_start(args, format);
    vfprintf(fd, format, args);
    va_end(args);

    fputs("\033[0m", fd);
    fputc('\n', fd);
}

void zetaLogN(FILE *fd) {
    fputc('\n', fd);
}
