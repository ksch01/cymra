
/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>
#include <stdlib.h>

#include "platform/cy_socket.h"
#include "util/cy_config.h"
#include "util/cy_result.h"

#include "http/cy_http.h"
#include "http/cy_http_parser.h"
#include "http/cy_http_response.h"

#ifndef CY_SERVER_PORT_HTTP
#define CY_SERVER_PORT_HTTP 80
#endif

#ifndef CY_HTTP_MAX_ACCEPTS_PER_POLL
#define CY_HTTP_MAX_ACCEPTS_PER_POLL 64
#endif

#ifndef CY_HTTP_MAX_RESPONSE_SIZE
#define CY_HTTP_MAX_RESPONSE_SIZE 16384
#endif

#ifndef CY_HTTP_HEADER_TIMEOUT_MS
#define CY_HTTP_HEADER_TIMEOUT_MS 5000
#endif

#ifndef CY_HTTP_REQUEST_TIMEOUT_MS
#define CY_HTTP_REQUEST_TIMEOUT_MS 30000
#endif

typedef enum CyHttpClientState {
    CY_HTTP_CLIENT_UNUSED,
    CY_HTTP_CLIENT_READING,
    CY_HTTP_CLIENT_PROCESSING,
    CY_HTTP_CLIENT_WRITING
} CyHttpClientState;

typedef struct CyHttpClient {
    CySocket socket;
    CyHttpClientState state;

    uint64_t connectedAt;
    uint64_t lastActivity;

    size_t received;
    CyHttpParser parser;
    char requestBuffer[CY_HTTP_BUFFER_SIZE];

    size_t responseLength;
    size_t responseSent;
    char responseBuffer[CY_HTTP_MAX_RESPONSE_SIZE];

    size_t nextFree;
} CyHttpClient;

typedef struct CyHttpServer {
    CySocket socket;
    unsigned short port;

    CyHttpClient *clients;
    size_t clientCount;
    size_t clientCapacity;

    size_t requestCount;

    // Head of the free-client-slot list.
    size_t freeClientHead;

    // Rotating start index for client polling.
    size_t pollCursor;
} CyHttpServer;

CyResult cyCreateHttpServer(
    CyHttpServer *server,
    size_t clientCapacity
);

void cyDestroyHttpServer(CyHttpServer *server);

/*
 * Polls the server and returns at most one completed request.
 *
 * The returned request remains valid until cySetHttpResponse()
 * is called for it or its client is disconnected.
 *
 * If no request is ready, *request is nullptr.
 */
CyResult cyGetHttpRequest(
    CyHttpServer *server,
    CyHttpRequest **request
);

/*
 * Serializes and queues a response for the client that owns request.
 * A partially sent response is completed by subsequent calls to
 * cyGetHttpRequest().
 */
CyResult cySetHttpResponse(
    CyHttpServer *server,
    const CyHttpRequest *request,
    const CyHttpResponse *response
);