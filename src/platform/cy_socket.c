/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#include "platform/cy_socket.h"

#ifdef _WIN32
WSADATA cySocketWsa;
#endif