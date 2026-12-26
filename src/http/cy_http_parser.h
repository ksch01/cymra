/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "http/cy_http.h"

typedef enum CyHttpParseResult {
    CY_HTTP_PARSE_INCOMPLETE,
    CY_HTTP_PARSE_COMPLETE,
    CY_HTTP_PARSE_ERROR
} CyHttpParseResult;

typedef enum CyHttpParseError {
    CY_HTTP_PARSE_ERROR_NONE,
    CY_HTTP_PARSE_ERROR_BAD_REQUEST,
    CY_HTTP_PARSE_ERROR_URI_TOO_LONG,
    CY_HTTP_PARSE_ERROR_HEADERS_TOO_LARGE,
    CY_HTTP_PARSE_ERROR_TOO_MANY_HEADERS,
    CY_HTTP_PARSE_ERROR_PAYLOAD_TOO_LARGE,
    CY_HTTP_PARSE_ERROR_UNSUPPORTED_TRANSFER_ENCODING
} CyHttpParseError;

typedef enum CyHttpParserState {
    CY_HTTP_PARSER_REQUEST_LINE,
    CY_HTTP_PARSER_HEADERS,
    CY_HTTP_PARSER_BODY,
    CY_HTTP_PARSER_COMPLETE,
    CY_HTTP_PARSER_ERROR
} CyHttpParserState;

typedef struct CyHttpParser {
    CyHttpParserState state;
    CyHttpParseError error;

    size_t cursor;
    size_t headerEnd;
    size_t contentLength;

    bool hasContentLength;
    bool hasTransferEncoding;

    CyHttpRequest request;
} CyHttpParser;

void cyHttpParserInit(CyHttpParser* parser);

CyHttpParseResult cyHttpParserParse(
    CyHttpParser* parser,
    char* buffer,
    size_t bufferCapacity,
    size_t received
);
