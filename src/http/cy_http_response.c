/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#include "cy_http_response.h"

#include <stdio.h>
#include <string.h>

static bool cyHttpValidateHeaderName(const CyString name) {
    if (name.data == nullptr || name.length == 0)
        return false;

    for (size_t i = 0; i < name.length; ++i) {
        if (!cyHttpIsTokenChar(name.data[i]))
            return false;
    }

    return true;
}

static bool cyHttpValidateHeaderValue(const CyString value) {
    if (value.length > 0 && value.data == nullptr)
        return false;

    for (size_t i = 0; i < value.length; ++i) {
        const unsigned char c = (unsigned char)value.data[i];

        /*
         * Reject control characters except horizontal tab.
         * Also reject DEL.
         */
        if ((c < 0x20 && c != '\t') || c == 0x7f)
            return false;
    }

    return true;
}

void cyHttpResponseInit(CyHttpResponse* response) {
    *response = (CyHttpResponse) {
        .statusCode = 200
    };
}

bool cyHttpResponseSetStatus(
    CyHttpResponse* response,
    const unsigned int statusCode
) {
    if (statusCode < 100 || statusCode > 599)
        return false;

    response->statusCode = statusCode;

    return true;
}

bool cyHttpResponseAddHeader(
    CyHttpResponse* response,
    const CyString name,
    const CyString value
) {
    if (response->headerCount >= CY_HTTP_MAX_RESPONSE_HEADERS)
        return false;

    if (!cyHttpValidateHeaderName(name))
        return false;

    if (!cyHttpValidateHeaderValue(value))
        return false;

    response->headers[response->headerCount++] = (CyHttpHeader) {
        .name = name,
        .value = value
    };

    return true;
}

bool cyHttpResponseSetBody(
    CyHttpResponse* response,
    const CyString body
) {
    if (body.length > 0 && body.data == nullptr)
        return false;

    response->body = body;

    return true;
}

static bool cyHttpResponseHasHeader(
    const CyHttpResponse* response,
    const char* name
) {
    for (size_t i = 0; i < response->headerCount; ++i) {
        if (cyHttpViewEqualsIgnoreCase(response->headers[i].name, name))
            return true;
    }

    return false;
}

static bool cyHttpWrite(
    char* buffer,
    const size_t bufferCapacity,
    size_t* position,
    const char* data,
    const size_t length
) {
    if (length > bufferCapacity - *position)
        return false;

    if (length > 0)
        memcpy(buffer + *position, data, length);

    *position += length;

    return true;
}

CyHttpSerializeResult cyHttpSerializeResponse(
    const CyHttpResponse* response,
    char* buffer,
    const size_t bufferCapacity,
    size_t* bytesWritten
) {
    if (bytesWritten != NULL)
        *bytesWritten = 0;

    if (response == NULL || buffer == NULL || bytesWritten == NULL)
        return CY_HTTP_SERIALIZE_ERROR_INVALID_ARGUMENT;

    if (response->statusCode < 100 || response->statusCode > 599 ||
        response->headerCount > CY_HTTP_MAX_RESPONSE_HEADERS ||
        (response->body.length > 0 && response->body.data == NULL))
        return CY_HTTP_SERIALIZE_ERROR_INVALID_RESPONSE;

    /*
     * Content-Length is generated automatically.
     * User-provided Content-Length is rejected for now.
     */
    if (cyHttpResponseHasHeader(response, "Content-Length"))
        return CY_HTTP_SERIALIZE_ERROR_INVALID_RESPONSE;

    size_t position = 0;

    char statusLine[64];

    const int statusLength = snprintf(
        statusLine,
        sizeof(statusLine),
        "HTTP/1.1 %u\r\n",
        response->statusCode
    );

    if (statusLength < 0 ||
        (size_t)statusLength >= sizeof(statusLine))
        return CY_HTTP_SERIALIZE_ERROR_INVALID_RESPONSE;

    if (!cyHttpWrite(
            buffer,
            bufferCapacity,
            &position,
            statusLine,
            (size_t)statusLength))
        return CY_HTTP_SERIALIZE_ERROR_BUFFER_TOO_SMALL;

    /*
     * Serialize response headers.
     */
    for (size_t i = 0; i < response->headerCount; ++i) {
        const CyHttpHeader* header = &response->headers[i];

        if (!cyHttpValidateHeaderName(header->name) ||
            !cyHttpValidateHeaderValue(header->value))
            return CY_HTTP_SERIALIZE_ERROR_INVALID_RESPONSE;

        if (!cyHttpWrite(
                buffer, bufferCapacity, &position,
                header->name.data, header->name.length) ||
            !cyHttpWrite(
                buffer, bufferCapacity, &position,
                ": ", 2) ||
            !cyHttpWrite(
                buffer, bufferCapacity, &position,
                header->value.data, header->value.length) ||
            !cyHttpWrite(
                buffer, bufferCapacity, &position,
                "\r\n", 2))
            return CY_HTTP_SERIALIZE_ERROR_BUFFER_TOO_SMALL;
    }

    /*
     * Automatically generated Content-Length.
     */
    char contentLength[32];

    const int contentLengthSize = snprintf(
        contentLength,
        sizeof(contentLength),
        "Content-Length: %zu\r\n",
        response->body.length
    );

    if (contentLengthSize < 0 ||
        (size_t)contentLengthSize >= sizeof(contentLength))
        return CY_HTTP_SERIALIZE_ERROR_INVALID_RESPONSE;

    if (!cyHttpWrite(
            buffer,
            bufferCapacity,
            &position,
            contentLength,
            (size_t)contentLengthSize))
        return CY_HTTP_SERIALIZE_ERROR_BUFFER_TOO_SMALL;

    /*
     * End of headers.
     */
    if (!cyHttpWrite(
            buffer,
            bufferCapacity,
            &position,
            "\r\n",
            2))
        return CY_HTTP_SERIALIZE_ERROR_BUFFER_TOO_SMALL;

    /*
     * Binary-safe body serialization.
     */
    if (!cyHttpWrite(
            buffer,
            bufferCapacity,
            &position,
            response->body.data,
            response->body.length))
        return CY_HTTP_SERIALIZE_ERROR_BUFFER_TOO_SMALL;

    *bytesWritten = position;

    return CY_HTTP_SERIALIZE_SUCCESS;
}