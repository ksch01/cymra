/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#include "cy_http_parser.h"

#include <string.h>

void cyHttpParserInit(CyHttpParser *parser) {
    if (parser == nullptr)
        return;

    *parser = (CyHttpParser) {
        .state = CY_HTTP_PARSER_REQUEST_LINE,
        .error = CY_HTTP_PARSE_ERROR_NONE
    };
}

typedef enum CyHttpLineResult {
    CY_HTTP_LINE_INCOMPLETE,
    CY_HTTP_LINE_COMPLETE,
    CY_HTTP_LINE_INVALID
} CyHttpLineResult;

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

static CyHttpRequestMethod cyHttpGetMethod(const CyString method) {
#define CY_HTTP_MATCH_METHOD(name, value) \
        if (method.length == sizeof(name) - 1 && \
            memcmp(method.data, name, sizeof(name) - 1) == 0) \
            return value;

    CY_HTTP_MATCH_METHOD("GET",     CY_HTTP_METHOD_GET)
    CY_HTTP_MATCH_METHOD("HEAD",    CY_HTTP_METHOD_HEAD)
    CY_HTTP_MATCH_METHOD("POST",    CY_HTTP_METHOD_POST)
    CY_HTTP_MATCH_METHOD("PUT",     CY_HTTP_METHOD_PUT)
    CY_HTTP_MATCH_METHOD("DELETE",  CY_HTTP_METHOD_DELETE)
    CY_HTTP_MATCH_METHOD("CONNECT", CY_HTTP_METHOD_CONNECT)
    CY_HTTP_MATCH_METHOD("OPTIONS", CY_HTTP_METHOD_OPTIONS)
    CY_HTTP_MATCH_METHOD("TRACE",   CY_HTTP_METHOD_TRACE)
    CY_HTTP_MATCH_METHOD("PATCH",   CY_HTTP_METHOD_PATCH)

    #undef CY_HTTP_MATCH_METHOD

    return CY_HTTP_METHOD_UNKNOWN;
}

static CyHttpLineResult cyHttpFindLine(
    const char* buffer,
    const size_t received,
    const size_t start,
    size_t* lineEnd
) {
    for (size_t i = start; i < received; ++i) {
        if (buffer[i] == '\n') {
            if (i == start || buffer[i - 1] != '\r')
                return CY_HTTP_LINE_INVALID;

            *lineEnd = i - 1;
            return CY_HTTP_LINE_COMPLETE;
        }

        if (buffer[i] == '\r') {
            if (i + 1 == received)
                return CY_HTTP_LINE_INCOMPLETE;

            if (buffer[i + 1] != '\n')
                return CY_HTTP_LINE_INVALID;
        }
    }

    return CY_HTTP_LINE_INCOMPLETE;
}

static bool cyHttpParseContentLength(
    const CyString value,
    size_t* result
) {
    if (value.length == 0)
        return false;

    size_t length = 0;

    for (size_t i = 0; i < value.length; ++i) {
        const char c = value.data[i];

        if (c < '0' || c > '9')
            return false;

        const size_t digit = (size_t)(c - '0');

        if (length > (SIZE_MAX - digit) / 10)
            return false;

        length = length * 10 + digit;
    }

    *result = length;
    return true;
}

static bool cyHttpParseRequestLine(
    CyHttpParser* parser,
    const char* buffer,
    const size_t lineEnd
) {
    size_t firstSpace = SIZE_MAX;
    size_t secondSpace = SIZE_MAX;

    for (size_t i = 0; i < lineEnd; ++i) {
        if (buffer[i] == ' ') {
            if (firstSpace == SIZE_MAX)
                firstSpace = i;
            else if (secondSpace == SIZE_MAX)
                secondSpace = i;
            else
                return false;
        }
    }

    if (firstSpace == SIZE_MAX ||
        secondSpace == SIZE_MAX ||
        firstSpace == 0 ||
        secondSpace == firstSpace + 1 ||
        secondSpace + 1 >= lineEnd)
        return false;

    const CyString method = {
        .data = buffer,
        .length = firstSpace
    };

    CyString target = {
        .data = buffer + firstSpace + 1,
        .length = secondSpace - firstSpace - 1
    };

    const CyString protocol = {
        .data = buffer + secondSpace + 1,
        .length = lineEnd - secondSpace - 1
    };

    for (size_t i = 0; i < method.length; ++i) {
        if (!cyHttpIsTokenChar(method.data[i]))
            return false;
    }

    for (size_t i = 0; i < target.length; ++i) {
        const unsigned char c = (unsigned char)target.data[i];

        if (c <= 0x20 || c == 0x7f)
            return false;
    }

    if (target.length > CY_HTTP_MAX_REQUEST_TARGET_SIZE)
        return false;

    parser->request.method = cyHttpGetMethod(method);
#ifdef CY_HTTP_ENABLE_CUSTOM_REQUEST_METHODS
    parser->request.methodName = method;
#endif

    if (cyHttpViewEqualsIgnoreCase(protocol, "HTTP/1.1"))
        parser->request.protocol = CY_HTTP_PROTOCOL_1_1;
    else if (cyHttpViewEqualsIgnoreCase(protocol, "HTTP/1.0"))
        parser->request.protocol = CY_HTTP_PROTOCOL_1_0;
    else
        return false;

    size_t queryIndex = target.length;

    for (size_t i = 0; i < target.length; ++i) {
        if (target.data[i] == '?') {
            queryIndex = i;
            break;
        }
    }

    parser->request.path = (CyString) {
        .data = target.data,
        .length = queryIndex
    };

    if (queryIndex < target.length) {
        parser->request.query = (CyString) {
            .data = target.data + queryIndex + 1,
            .length = target.length - queryIndex - 1
        };
    }

    return true;
}

static bool cyHttpParseHeader(
    CyHttpParser* parser,
    char* buffer,
    const size_t lineStart,
    const size_t lineEnd
) {
    if (parser->request.headerCount >= CY_HTTP_MAX_REQUEST_HEADERS)
        return false;

    if (lineStart == lineEnd ||
        buffer[lineStart] == ' ' ||
        buffer[lineStart] == '\t')
        return false;

    size_t colon = SIZE_MAX;

    for (size_t i = lineStart; i < lineEnd; ++i) {
        if (buffer[i] == ':') {
            colon = i;
            break;
        }
    }

    if (colon == SIZE_MAX || colon == lineStart)
        return false;

    for (size_t i = lineStart; i < colon; ++i) {
        if (!cyHttpIsTokenChar(buffer[i]))
            return false;
    }

    size_t valueStart = colon + 1;
    size_t valueEnd = lineEnd;

    while (valueStart < valueEnd &&
           (buffer[valueStart] == ' ' || buffer[valueStart] == '\t'))
        ++valueStart;

    while (valueEnd > valueStart &&
           (buffer[valueEnd - 1] == ' ' || buffer[valueEnd - 1] == '\t'))
        --valueEnd;

    for (size_t i = valueStart; i < valueEnd; ++i) {
        unsigned char c = (unsigned char)buffer[i];

        if ((c < 0x20 && c != '\t') || c == 0x7f)
            return false;
    }

    const CyHttpHeader header = {
        .name = {
            .data = buffer + lineStart,
            .length = colon - lineStart
        },
        .value = {
            .data = buffer + valueStart,
            .length = valueEnd - valueStart
        }
    };

    parser->request.headers[parser->request.headerCount++] = header;

    if (cyHttpViewEqualsIgnoreCase(header.name, "Content-Length")) {
        size_t contentLength;

        if (parser->hasContentLength)
            return false;

        if (!cyHttpParseContentLength(header.value, &contentLength))
            return false;

        parser->hasContentLength = true;
        parser->contentLength = contentLength;
    }

    if (cyHttpViewEqualsIgnoreCase(header.name, "Transfer-Encoding"))
        parser->hasTransferEncoding = true;

    return true;
}

static CyHttpParseResult cyHttpParserFail(
    CyHttpParser* parser,
    const CyHttpParseError error
) {
    parser->state = CY_HTTP_PARSER_ERROR;
    parser->error = error;
    return CY_HTTP_PARSE_ERROR;
}

CyHttpParseResult cyHttpParserParse(
    CyHttpParser* parser,
    char* buffer,
    const size_t bufferCapacity,
    const size_t received
) {
    if (parser == NULL || buffer == NULL)
        return CY_HTTP_PARSE_ERROR;

    if (parser->state == CY_HTTP_PARSER_ERROR)
        return CY_HTTP_PARSE_ERROR;

    if (parser->state == CY_HTTP_PARSER_COMPLETE)
        return CY_HTTP_PARSE_COMPLETE;

    if (received > bufferCapacity)
        return cyHttpParserFail(
            parser,
            CY_HTTP_PARSE_ERROR_BAD_REQUEST
        );

    while (parser->state == CY_HTTP_PARSER_REQUEST_LINE ||
           parser->state == CY_HTTP_PARSER_HEADERS) {

        size_t lineEnd;

        const CyHttpLineResult lineResult = cyHttpFindLine(
            buffer,
            received,
            parser->cursor,
            &lineEnd
        );

        if (lineResult == CY_HTTP_LINE_INVALID)
            return cyHttpParserFail(
                parser,
                CY_HTTP_PARSE_ERROR_BAD_REQUEST
            );

        if (lineResult == CY_HTTP_LINE_INCOMPLETE) {
            if (received >= CY_HTTP_MAX_REQUEST_HEADER_SIZE)
                return cyHttpParserFail(
                    parser,
                    CY_HTTP_PARSE_ERROR_HEADERS_TOO_LARGE
                );

            return CY_HTTP_PARSE_INCOMPLETE;
        }

        if (lineEnd + 2 > CY_HTTP_MAX_REQUEST_HEADER_SIZE)
            return cyHttpParserFail(
                parser,
                CY_HTTP_PARSE_ERROR_HEADERS_TOO_LARGE
            );

        if (parser->state == CY_HTTP_PARSER_REQUEST_LINE) {
            if (!cyHttpParseRequestLine(parser, buffer, lineEnd))
                return cyHttpParserFail(
                    parser,
                    CY_HTTP_PARSE_ERROR_BAD_REQUEST
                );

            parser->cursor = lineEnd + 2;
            parser->state = CY_HTTP_PARSER_HEADERS;
            continue;
        }

        if (lineEnd == parser->cursor) {
            parser->headerEnd = lineEnd + 2;

            size_t hostCount = 0;

            for (size_t i = 0; i < parser->request.headerCount; ++i) {
                if (cyHttpViewEqualsIgnoreCase(
                        parser->request.headers[i].name,
                        "Host"))
                    ++hostCount;
            }

            if (parser->request.protocol == CY_HTTP_PROTOCOL_1_1 &&
                hostCount != 1)
                return cyHttpParserFail(
                    parser,
                    CY_HTTP_PARSE_ERROR_BAD_REQUEST
                );

            if (parser->hasTransferEncoding &&
                parser->hasContentLength)
                return cyHttpParserFail(
                    parser,
                    CY_HTTP_PARSE_ERROR_BAD_REQUEST
                );

            if (parser->hasTransferEncoding)
                return cyHttpParserFail(
                    parser,
                    CY_HTTP_PARSE_ERROR_UNSUPPORTED_TRANSFER_ENCODING
                );

            if (parser->contentLength > CY_HTTP_MAX_REQUEST_BODY_SIZE)
                return cyHttpParserFail(
                    parser,
                    CY_HTTP_PARSE_ERROR_PAYLOAD_TOO_LARGE
                );

            if (parser->contentLength >
                bufferCapacity - parser->headerEnd)
                return cyHttpParserFail(
                    parser,
                    CY_HTTP_PARSE_ERROR_PAYLOAD_TOO_LARGE
                );

            parser->request.body = (CyString) {
                .data = buffer + parser->headerEnd,
                .length = parser->contentLength
            };

            parser->state = CY_HTTP_PARSER_BODY;
            parser->cursor = parser->headerEnd;
            break;
        }

        if (!cyHttpParseHeader(
                parser,
                buffer,
                parser->cursor,
                lineEnd))
            return cyHttpParserFail(
                parser,
                CY_HTTP_PARSE_ERROR_BAD_REQUEST
            );

        parser->cursor = lineEnd + 2;
    }

    if (parser->state == CY_HTTP_PARSER_BODY) {
        const size_t bodyReceived = received - parser->headerEnd;

        if (bodyReceived < parser->contentLength)
            return CY_HTTP_PARSE_INCOMPLETE;

        parser->state = CY_HTTP_PARSER_COMPLETE;
        return CY_HTTP_PARSE_COMPLETE;
    }

    return CY_HTTP_PARSE_INCOMPLETE;
}