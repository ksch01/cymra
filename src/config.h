/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#pragma once

// define detected http methods
#define CY_HTTP_ENABLE_GET
// #define CY_HTTP_ENABLE_CUSTOM_REQUEST_METHODS

// define build type dependent loging behavior
#ifdef CYMRA_BUILD_DEBUG
#define CY_LOG_LVL 2
#else
#define CY_NOLOG
#endif
