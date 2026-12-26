/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "util/cy_config.h"
#include "util/cy_string.h"

typedef enum CyHttpRequestMethod {
    CY_HTTP_METHOD_UNKNOWN = 0,
    CY_HTTP_METHOD_GET,
    CY_HTTP_METHOD_HEAD,
    CY_HTTP_METHOD_POST,
    CY_HTTP_METHOD_PUT,
    CY_HTTP_METHOD_DELETE,
    CY_HTTP_METHOD_CONNECT,
    CY_HTTP_METHOD_OPTIONS,
    CY_HTTP_METHOD_TRACE,
    CY_HTTP_METHOD_PATCH
} CyHttpRequestMethod;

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

#ifndef CY_HTTP_MAX_RESPONSE_HEADERS
#define CY_HTTP_MAX_RESPONSE_HEADERS 16
#endif

typedef struct CyHttpResponse {
    unsigned int statusCode;

    CyHttpHeader headers[CY_HTTP_MAX_RESPONSE_HEADERS];
    size_t headerCount;

    CyString body;
} CyHttpResponse;

static bool cyHttpIsTokenChar(const char c) {
    if ((c >= 'a' && c <= 'z') ||
        (c >= 'A' && c <= 'Z') ||
        (c >= '0' && c <= '9'))
        return true;

    switch (c) {
        case '!':
        case '#':
        case '$':
        case '%':
        case '&':
        case '\'':
        case '*':
        case '+':
        case '-':
        case '.':
        case '^':
        case '_':
        case '`':
        case '|':
        case '~':
            return true;

        default:
            return false;
    }
}