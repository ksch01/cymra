/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "http/cy_http.h"

/*
 * Initializes a response with status code 200.
 */
void cyHttpResponseInit(CyHttpResponse* response);

/*
 * Sets the HTTP status code.
 * Valid range: 100-599.
 */
bool cyHttpResponseSetStatus(
    CyHttpResponse* response,
    unsigned int statusCode
);

/*
 * Adds a header to the response.
 * Header name and value are referenced, not copied.
 */
bool cyHttpResponseAddHeader(
    CyHttpResponse* response,
    CyString name,
    CyString value
);

/*
 * Sets the response body.
 * Body data is referenced, not copied.
 */
bool cyHttpResponseSetBody(
    CyHttpResponse* response,
    CyString body
);

typedef enum CyHttpSerializeResult {
    CY_HTTP_SERIALIZE_SUCCESS,
    CY_HTTP_SERIALIZE_ERROR_INVALID_ARGUMENT,
    CY_HTTP_SERIALIZE_ERROR_INVALID_RESPONSE,
    CY_HTTP_SERIALIZE_ERROR_BUFFER_TOO_SMALL
} CyHttpSerializeResult;

CyHttpSerializeResult cyHttpSerializeResponse(
    const CyHttpResponse* response,
    CyHttpRequestMethod requestMethod,
    char* buffer,
    size_t bufferCapacity,
    size_t* bytesWritten
);