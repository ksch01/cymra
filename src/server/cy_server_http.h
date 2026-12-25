/*
 * Cymra Engine
 * Copyright (c) 2026
 */

#pragma once

#ifdef __has_include
    #if __has_include("config.h")
        #include "config.h"
    #endif
#else
    #include "config.h"
#endif

#include <stdint.h>
#include <stdlib.h>
#include "platform/cy_socket.h"
#include "util/cy_result.h"

constexpr unsigned short CY_SERVER_PORT_HTTP = 80;
constexpr unsigned short CY_SERVER_PORT_HTTPS = 443;

#ifndef CY_HTTP_MAX_REQUEST_TARGET_SIZE
#define CY_HTTP_MAX_REQUEST_TARGET_SIZE 255
#endif

#ifndef CY_HTTP_MAX_REQUEST_HEADER_SIZE
#define CY_HTTP_MAX_REQUEST_HEADER_SIZE 4095
#endif

#ifndef CY_HTTP_MAX_REQUEST_BODY_SIZE
#define CY_HTTP_MAX_REQUEST_BODY_SIZE 16384
#endif

#ifndef CY_HTTP_MAX_REQUEST_HEADERS
#define CY_HTTP_MAX_REQUEST_HEADERS 64
#endif

constexpr size_t CY_HTTP_BUFFER_SIZE = CY_HTTP_MAX_REQUEST_HEADER_SIZE + 1 + CY_HTTP_MAX_REQUEST_BODY_SIZE;

constexpr unsigned int CY_HTTP_MAX_ACCEPTS_PER_POLL = 64;

typedef enum CyHttpProtocol {
    CY_HTTP_PROTOCOL_1_1,
    CY_HTTP_PROTOCOL_1_0,
    CY_HTTP_PROTOCOL_INVALID
} CyHttpProtocol;

static const char* const CY_HTTP_PROTOCOL_STR[] = {
    "HTTP/1.1",
    "HTTP/1.0"
};

typedef enum CyHttpRequestMethod {
#ifdef CY_DETECT_HTTP_REQUEST_METHOD_GET
    CY_HTTP_REQUEST_METHOD_GET,
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_QUERY
    CY_HTTP_REQUEST_METHOD_QUERY,
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_HEAD
    CY_HTTP_REQUEST_METHOD_HEAD,
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_POST
    CY_HTTP_REQUEST_METHOD_POST,
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_PUT
    CY_HTTP_REQUEST_METHOD_PUT,
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_DELETE
    CY_HTTP_REQUEST_METHOD_DELETE,
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_CONNECT
    CY_HTTP_REQUEST_METHOD_CONNECT,
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_OPTIONS
    CY_HTTP_REQUEST_METHOD_OPTIONS,
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_TRACE
    CY_HTTP_REQUEST_METHOD_TRACE,
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_PATCH
    CY_HTTP_REQUEST_METHOD_PATCH,
#endif

    CY_HTTP_REQUEST_METHOD_UNKNOWN,
    CY_HTTP_REQUEST_METHOD_INVALID
} CyHttpRequestMethod;

static const char* const CY_HTTP_REQUEST_METHOD_STR[] = {
#ifdef CY_DETECT_HTTP_REQUEST_METHOD_GET
    "GET",
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_QUERY
    "QUERY",
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_HEAD
    "HEAD",
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_POST
    "POST",
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_PUT
    "PUT",
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_DELETE
    "DELETE",
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_CONNECT
    "CONNECT",
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_OPTIONS
    "OPTIONS",
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_TRACE
    "TRACE",
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_PATCH
    "PATCH",
#endif

    "UNKNOWN"
};

typedef enum CyHttpResponseCode {
    CY_HTTP_RESPONSE_CODE_OK,
    CY_HTTP_RESPONSE_CODE_CONTINUE,
    CY_HTTP_RESPONSE_CODE_SWITCHING_PROTOCOLS,
    CY_HTTP_RESPONSE_CODE_PROCESSING,
    CY_HTTP_RESPONSE_CODE_EARLY_HINTS,
    CY_HTTP_RESPONSE_CODE_CREATED,
    CY_HTTP_RESPONSE_CODE_ACCEPTED,
    CY_HTTP_RESPONSE_CODE_NON_AUTHORITATIVE_INFORMATION,
    CY_HTTP_RESPONSE_CODE_NO_CONTENT,
    CY_HTTP_RESPONSE_CODE_RESET_CONTENT,
    CY_HTTP_RESPONSE_CODE_PARTIAL_CONTENT,
    CY_HTTP_RESPONSE_CODE_MULTI_STATUS,
    CY_HTTP_RESPONSE_CODE_ALREADY_REPORTED,
    CY_HTTP_RESPONSE_CODE_IM_USED,
    CY_HTTP_RESPONSE_CODE_MULTIPLE_CHOICES,
    CY_HTTP_RESPONSE_CODE_MOVED_PERMANENTLY,
    CY_HTTP_RESPONSE_CODE_FOUND,
    CY_HTTP_RESPONSE_CODE_SEE_OTHER,
    CY_HTTP_RESPONSE_CODE_NOT_MODIFIED,
    CY_HTTP_RESPONSE_CODE_USE_PROXY,
    CY_HTTP_RESPONSE_CODE_UNUSED,
    CY_HTTP_RESPONSE_CODE_PERMANENT_REDIRECT,
    CY_HTTP_RESPONSE_CODE_BAD_REQUEST,
    CY_HTTP_RESPONSE_CODE_UNAUTHORIZED,
    CY_HTTP_RESPONSE_CODE_PAYMENT_REQUIRED,
    CY_HTTP_RESPONSE_CODE_FORBIDDEN,
    CY_HTTP_RESPONSE_CODE_NOT_FOUND,
    CY_HTTP_RESPONSE_CODE_METHOD_NOT_ALLOWED,
    CY_HTTP_RESPONSE_CODE_NOT_ACCEPTABLE,
    CY_HTTP_RESPONSE_CODE_PROXY_AUTHENTICATION_REQUIRED,
    CY_HTTP_RESPONSE_CODE_REQUEST_TIMEOUT,
    CY_HTTP_RESPONSE_CODE_CONFLICT,
    CY_HTTP_RESPONSE_CODE_GONE,
    CY_HTTP_RESPONSE_CODE_LENGTH_REQUIRED,
    CY_HTTP_RESPONSE_CODE_PRECONDITION_FAILED,
    CY_HTTP_RESPONSE_CODE_CONTENT_TOO_LARGE,
    CY_HTTP_RESPONSE_CODE_URI_TOO_LONG,
    CY_HTTP_RESPONSE_CODE_UNSUPPORTED_MEDIA_TYPE,
    CY_HTTP_RESPONSE_CODE_RANGE_NOT_SATISFIABLE,
    CY_HTTP_RESPONSE_CODE_EXPECTATION_FAILED,
    CY_HTTP_RESPONSE_CODE_IM_A_TEAPOT,
    CY_HTTP_RESPONSE_CODE_MISDIRECTED_REQUEST,
    CY_HTTP_RESPONSE_CODE_UNPROCESSABLE_CONTENT,
    CY_HTTP_RESPONSE_CODE_LOCKED,
    CY_HTTP_RESPONSE_CODE_FAILED_DEPENDENCY,
    CY_HTTP_RESPONSE_CODE_TOO_EARLY,
    CY_HTTP_RESPONSE_CODE_UPGRADE_REQUIRED,
    CY_HTTP_RESPONSE_CODE_PRECONDITION_REQUIRED,
    CY_HTTP_RESPONSE_CODE_TOO_MANY_REQUESTS,
    CY_HTTP_RESPONSE_CODE_REQUEST_HEADER_FIELDS_TOO_LARGE,
    CY_HTTP_RESPONSE_CODE_UNAVAILABLE_FOR_LEGAL_REASONS,
    CY_HTTP_RESPONSE_CODE_INTERNAL_SERVER_ERROR,
    CY_HTTP_RESPONSE_CODE_NOT_IMPLEMENTED,
    CY_HTTP_RESPONSE_CODE_BAD_GATEWAY,
    CY_HTTP_RESPONSE_CODE_SERVICE_UNAVAILABLE,
    CY_HTTP_RESPONSE_CODE_GATEWAY_TIMEOUT,
    CY_HTTP_RESPONSE_CODE_HTTP_VERSION_NOT_SUPPORTED,
    CY_HTTP_RESPONSE_CODE_VARIANT_ALSO_NEGOTIATES,
    CY_HTTP_RESPONSE_CODE_INSUFFICIENT_STORAGE,
    CY_HTTP_RESPONSE_CODE_LOOP_DETECTED,
    CY_HTTP_RESPONSE_CODE_NOT_EXTENDED,
    CY_HTTP_RESPONSE_CODE_NETWORK_AUTHENTICATION_REQUIRED
} CyHttpResponseCode;

static const char* const CY_HTTP_RESPONSE_CODE_STR[] = {
    "200 OK",
    "100 Continue",
    "101 Switching Protocols",
    "102 Processing",
    "103 Early Hints",
    "201 Created",
    "202 Accepted",
    "203 Non-Authoritative Information",
    "204 No Content",
    "205 Reset Content",
    "206 Partial Content",
    "207 Multi-Status",
    "208 Already Reported",
    "226 IM Used",
    "300 Multiple Choices",
    "301 Moved Permanently",
    "302 Found",
    "303 See Other",
    "304 Not Modified",
    "305 Use Proxy",
    "306 unused",
    "308 Permanent Redirect",
    "400 Bad Request",
    "401 Unauthorized",
    "402 Payment Required",
    "403 Forbidden",
    "404 Not Found",
    "405 Method Not Allowed",
    "406 Not Acceptable",
    "407 Proxy Authentication Required",
    "408 Request Timeout",
    "409 Conflict",
    "410 Gone",
    "411 Length Required",
    "412 Precondition Failed",
    "413 Content Too Large",
    "414 URI Too Long",
    "415 Unsupported Media Type",
    "416 Range Not Satisfiable",
    "417 Expectation Failed",
    "418 I'm a teapot",
    "421 Misdirected Request",
    "422 Unprocessable Content",
    "423 Locked",
    "424 Failed Dependency",
    "425 Too Early",
    "426 Upgrade Required",
    "428 Precondition Required",
    "429 Too Many Requests",
    "431 Request Header Fields Too Large",
    "451 Unavailable For Legal Reasons",
    "500 Internal Server Error",
    "501 Not Implemented",
    "502 Bad Gateway",
    "503 Service Unavailable",
    "504 Gateway Timeout",
    "505 HTTP Version Not Supported",
    "506 Variant Also Negotiates",
    "507 Insufficient Storage",
    "508 Loop Detected",
    "510 Not Extended",
    "511 Network Authentication Required"
};

typedef struct CyHttpRequestHeaderValue {
    char* name;
    size_t nameLength;
    char* value;
    size_t valueLength;
} CyHttpRequestHeaderValue;

typedef struct CyHttpRequest {
    CyHttpRequestMethod method;
    char* target;
    size_t targetLength;
    CyHttpProtocol protocol;

    char* headers[CY_HTTP_MAX_REQUEST_HEADERS];
    size_t headerCount;

    char* body;
    size_t contentLength;
} CyHttpRequest;

typedef enum CyHttpClientStatus {
    CY_HTTP_CLIENT_STATUS_UNUSED,
    CY_HTTP_CLIENT_STATUS_CONNECTED,
    CY_HTTP_CLIENT_STATUS_READY,
} CyHttpClientStatus;

typedef struct CyHttpClient {
    CySocket socket;

    char buffer[CY_HTTP_BUFFER_SIZE];
    size_t received;

    CyHttpClientStatus status;
    CyHttpRequest request;
} CyHttpClient;

constexpr size_t CY_HTTP_MAX_SERVER_CLIENT_CAPACITY = SIZE_MAX / sizeof(CyHttpClient);

typedef struct CyHttpServer {
    CySocket socket;
    unsigned short port;

    CyHttpClient* clients;
    size_t clientCount;

    size_t requestCount;

    size_t clientCapacity;
} CyHttpServer;

typedef struct CyHttpResponse {
    size_t clientIndex;

    CyHttpResponseCode code;

    char** headers;
    unsigned int headerCount;

    char* body; size_t bodySize;
} CyHttpResponse;

CyResult cyCreateHttpServer(CyHttpServer* server, size_t clientCapacity);
static void cyDestroyHttpServer(const CyHttpServer* server) {
    free(server->clients);
    cySocketClose(server->socket);
}

CyResult cyGetHttpRequest(CyHttpServer* server, CyHttpRequest** request);

int cySetHttpResponse(CyHttpServer* server, const CyHttpRequest* request, const CyHttpResponse* response);
