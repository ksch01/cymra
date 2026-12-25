/*
 * Cymra Engine
 * Copyright (c) 2026
 */

#pragma once

// define detected http methods
#define CY_DETECT_HTTP_REQUEST_METHOD_GET

// define build type dependent loging behavior
#ifdef CYMRA_BUILD_DEBUG
#define CY_LOG_LVL 2
#else
#define CY_NOLOG
#endif
