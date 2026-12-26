/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "util/cy_config.h"
#include "util/cy_string.h"

typedef enum CyHttpRequestMethod {
#ifdef CY_HTTP_ENABLE_GET
    CY_HTTP_REQUEST_METHOD_GET,
#endif

#ifdef CY_HTTP_ENABLE_QUERY
    CY_HTTP_REQUEST_METHOD_QUERY,
#endif

#ifdef CY_HTTP_ENABLE_HEAD
    CY_HTTP_REQUEST_METHOD_HEAD,
#endif

#ifdef CY_HTTP_ENABLE_POST
    CY_HTTP_REQUEST_METHOD_POST,
#endif

#ifdef CY_HTTP_ENABLE_PUT
    CY_HTTP_REQUEST_METHOD_PUT,
#endif

#ifdef CY_HTTP_ENABLE_DELETE
    CY_HTTP_REQUEST_METHOD_DELETE,
#endif

#ifdef CY_HTTP_ENABLE_CONNECT
    CY_HTTP_REQUEST_METHOD_CONNECT,
#endif

#ifdef CY_HTTP_ENABLE_OPTIONS
    CY_HTTP_REQUEST_METHOD_OPTIONS,
#endif

#ifdef CY_HTTP_ENABLE_TRACE
    CY_HTTP_REQUEST_METHOD_TRACE,
#endif

#ifdef CY_HTTP_ENABLE_PATCH
    CY_HTTP_REQUEST_METHOD_PATCH,
#endif

#ifdef CY_HTTP_ENABLE_CUSTOM_REQUEST_METHODS
    CY_HTTP_REQUEST_METHOD_CUSTOM,
#endif

    CY_HTTP_REQUEST_METHOD_UNKNOWN
} CyHttpRequestMethod;
static const char* const CY_HTTP_REQUEST_METHOD_STR[] = {
#ifdef CY_HTTP_ENABLE_GET
    "GET",
#endif

#ifdef CY_HTTP_ENABLE_QUERY
    "QUERY",
#endif

#ifdef CY_HTTP_ENABLE_HEAD
    "HEAD",
#endif

#ifdef CY_HTTP_ENABLE_POST
    "POST",
#endif

#ifdef CY_HTTP_ENABLE_PUT
    "PUT",
#endif

#ifdef CY_HTTP_ENABLE_DELETE
    "DELETE",
#endif

#ifdef CY_HTTP_ENABLE_CONNECT
    "CONNECT",
#endif

#ifdef CY_HTTP_ENABLE_OPTIONS
    "OPTIONS",
#endif

#ifdef CY_HTTP_ENABLE_TRACE
    "TRACE",
#endif

#ifdef CY_HTTP_ENABLE_PATCH
    "PATCH",
#endif

#ifdef CY_HTTP_ENABLE_CUSTOM_REQUEST_METHODS
    "CUSTOM",
    "INVALID"
#else
    "UNKNOWN"
#endif
};

typedef enum CyHttpProtocol {
    CY_HTTP_PROTOCOL_1_1,
    CY_HTTP_PROTOCOL_1_0,
    CY_HTTP_PROTOCOL_INVALID
} CyHttpProtocol;
static const char* const CY_HTTP_PROTOCOL_STR[] = {
    "HTTP/1.1",
    "HTTP/1.0"
};

typedef struct CyHttpHeader {
    CyString name;
    CyString value;
} CyHttpHeader;

#ifndef CY_HTTP_MAX_REQUEST_HEADERS
#define CY_HTTP_MAX_REQUEST_HEADERS 32
#endif

#ifndef CY_HTTP_MAX_REQUEST_TARGET_SIZE
#define CY_HTTP_MAX_REQUEST_TARGET_SIZE 255
#endif

#ifndef CY_HTTP_MAX_REQUEST_HEADER_SIZE
#define CY_HTTP_MAX_REQUEST_HEADER_SIZE 4095
#endif

#ifndef CY_HTTP_MAX_REQUEST_BODY_SIZE
#define CY_HTTP_MAX_REQUEST_BODY_SIZE 16384
#endif

constexpr size_t CY_HTTP_BUFFER_SIZE = CY_HTTP_MAX_REQUEST_HEADER_SIZE + 1 + CY_HTTP_MAX_REQUEST_BODY_SIZE;

typedef struct CyHttpRequest {
    CyHttpRequestMethod method;
#ifdef CY_HTTP_ENABLE_CUSTOM_REQUEST_METHODS
    CyString methodName;
#endif

    CyString path;
    CyString query;

    CyHttpProtocol protocol;

    CyHttpHeader headers[CY_HTTP_MAX_REQUEST_HEADERS];
    size_t headerCount;

    CyString body;
} CyHttpRequest;