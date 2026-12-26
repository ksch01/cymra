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

static const char* cyHttpGetReasonPhrase(const unsigned int statusCode) {
    switch (statusCode) {
        case 100: return "Continue";
        case 101: return "Switching Protocols";
        case 200: return "OK";
        case 201: return "Created";
        case 202: return "Accepted";
        case 204: return "No Content";
        case 205: return "Reset Content";
        case 206: return "Partial Content";
        case 301: return "Moved Permanently";
        case 302: return "Found";
        case 304: return "Not Modified";
        case 307: return "Temporary Redirect";
        case 308: return "Permanent Redirect";
        case 400: return "Bad Request";
        case 401: return "Unauthorized";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 406: return "Not Acceptable";
        case 408: return "Request Timeout";
        case 409: return "Conflict";
        case 410: return "Gone";
        case 413: return "Content Too Large";
        case 415: return "Unsupported Media Type";
        case 418: return "I'm a Teapot";
        case 422: return "Unprocessable Content";
        case 429: return "Too Many Requests";
        case 500: return "Internal Server Error";
        case 501: return "Not Implemented";
        case 502: return "Bad Gateway";
        case 503: return "Service Unavailable";
        case 504: return "Gateway Timeout";
        default:  return "Unknown";
    }
}

static bool cyHttpStatusForbidsContent(const unsigned int statusCode) {
    return (statusCode >= 100 && statusCode < 200) ||
           statusCode == 204 ||
           statusCode == 205 ||
           statusCode == 304;
}

CyHttpSerializeResult cyHttpSerializeResponse(
    const CyHttpResponse* response,
    const CyHttpRequestMethod requestMethod,
    char* buffer,
    const size_t bufferCapacity,
    size_t* bytesWritten
) {
    *bytesWritten = 0;

    if (response->statusCode < 100 || response->statusCode > 599 ||
        response->headerCount > CY_HTTP_MAX_RESPONSE_HEADERS)
        return CY_HTTP_SERIALIZE_ERROR_INVALID_RESPONSE;

    if (cyHttpResponseHasHeader(response, "Content-Length"))
        return CY_HTTP_SERIALIZE_ERROR_INVALID_RESPONSE;

    const bool headRequest = requestMethod == CY_HTTP_METHOD_HEAD;
    const bool contentForbidden =
        cyHttpStatusForbidsContent(response->statusCode);

    if (contentForbidden && response->body.length > 0 &&
        response->statusCode != 304)
        return CY_HTTP_SERIALIZE_ERROR_INVALID_RESPONSE;

    const bool sendBody = !headRequest && !contentForbidden;

    size_t position = 0;

    char statusLine[128];

    const int statusLength = snprintf(
        statusLine,
        sizeof(statusLine),
        "HTTP/1.1 %u %s\r\n",
        response->statusCode,
        cyHttpGetReasonPhrase(response->statusCode)
    );

    if (statusLength < 0 ||
        (size_t)statusLength >= sizeof(statusLine))
        return CY_HTTP_SERIALIZE_ERROR_INVALID_RESPONSE;

    if (!cyHttpWrite(
            buffer, bufferCapacity, &position,
            statusLine, (size_t)statusLength))
        return CY_HTTP_SERIALIZE_ERROR_BUFFER_TOO_SMALL;

    for (size_t i = 0; i < response->headerCount; ++i) {
        const CyHttpHeader* header = &response->headers[i];

        if (!cyHttpValidateHeaderName(header->name) ||
            !cyHttpValidateHeaderValue(header->value))
            return CY_HTTP_SERIALIZE_ERROR_INVALID_RESPONSE;

        if (!cyHttpWrite(buffer, bufferCapacity, &position,
                         header->name.data, header->name.length) ||
            !cyHttpWrite(buffer, bufferCapacity, &position, ": ", 2) ||
            !cyHttpWrite(buffer, bufferCapacity, &position,
                         header->value.data, header->value.length) ||
            !cyHttpWrite(buffer, bufferCapacity, &position, "\r\n", 2))
            return CY_HTTP_SERIALIZE_ERROR_BUFFER_TOO_SMALL;
    }

    if (response->statusCode != 204 &&
        !(response->statusCode >= 100 && response->statusCode < 200)) {

        const size_t contentLength =
            response->statusCode == 205 ? 0 : response->body.length;

        char contentLengthHeader[32];

        const int length = snprintf(
            contentLengthHeader,
            sizeof(contentLengthHeader),
            "Content-Length: %zu\r\n",
            contentLength
        );

        if (length < 0 || (size_t)length >= sizeof(contentLengthHeader))
            return CY_HTTP_SERIALIZE_ERROR_INVALID_RESPONSE;

        if (!cyHttpWrite(buffer, bufferCapacity, &position,
                         contentLengthHeader, (size_t)length))
            return CY_HTTP_SERIALIZE_ERROR_BUFFER_TOO_SMALL;
    }

    if (!cyHttpWrite(buffer, bufferCapacity, &position, "\r\n", 2))
        return CY_HTTP_SERIALIZE_ERROR_BUFFER_TOO_SMALL;

    if (sendBody && !cyHttpWrite(
            buffer, bufferCapacity, &position,
            response->body.data, response->body.length))
        return CY_HTTP_SERIALIZE_ERROR_BUFFER_TOO_SMALL;

    *bytesWritten = position;

    return CY_HTTP_SERIALIZE_SUCCESS;
}