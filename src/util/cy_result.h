/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#pragma once

typedef enum CyResult {
    CY_RESULT_OK,
    CY_RESULT_ERROR,
    CY_RESULT_ERROR_ARGUMENT,
    CY_RESULT_ERROR_ALLOC,
    CY_RESULT_ERROR_SOCKET
} CyResult;