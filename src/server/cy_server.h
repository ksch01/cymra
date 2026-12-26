/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#pragma once
#include <signal.h>

#include "platform/cy_socket.h"

volatile sig_atomic_t CY_SERVERS_SHOULD_TERMINATE = false;

static void cyServerHandleSignal(int signal) {
    CY_SERVERS_SHOULD_TERMINATE = true;
}

static int cyServerInit() {
    if (cySocketInit() != 0) return 1;
    signal(SIGINT, cyServerHandleSignal);
    signal(SIGTERM, cyServerHandleSignal);
    return 0;
}
