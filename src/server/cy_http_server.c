
/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "server/cy_http_server.h"

#include "util/cy_log.h"
#include "util/cy_time.h"

#ifndef CY_HTTP_HEADER_TIMEOUT_MS
#define CY_HTTP_HEADER_TIMEOUT_MS 5000
#endif

#ifndef CY_HTTP_REQUEST_TIMEOUT_MS
#define CY_HTTP_REQUEST_TIMEOUT_MS 30000
#endif

#define CY_HTTP_NO_FREE_CLIENT SIZE_MAX

typedef enum CyHttpSendResult {
    CY_HTTP_SEND_ERROR = -1,
    CY_HTTP_SEND_PENDING = 0,
    CY_HTTP_SEND_COMPLETE = 1
} CyHttpSendResult;


/* -------------------------------------------------------------
 * Client slot management
 * ------------------------------------------------------------- */

static size_t cyHttpGetFreeClient(const CyHttpServer *server) {
    return server->freeClientHead;
}

static void cyHttpReleaseClientSlot(
    CyHttpServer *server,
    CyHttpClient *client
) {
    const size_t index = (size_t)(client - server->clients);

    client->socket = INVALID_SOCK;
    client->state = CY_HTTP_CLIENT_UNUSED;

    client->received = 0;
    client->responseLength = 0;
    client->responseSent = 0;

    client->nextFree = server->freeClientHead;
    server->freeClientHead = index;

    if (server->clientCount > 0) {
        server->clientCount--;
    }
}

static void cyHttpDisconnectClient(
    CyHttpServer *server,
    CyHttpClient *client
) {
    if (client->state == CY_HTTP_CLIENT_UNUSED) {
        return;
    }

    LOG_D(
        "HTTP client disconnected: received=%zu",
        client->received
    );

    cySocketClose(client->socket);
    cyHttpReleaseClientSlot(server, client);
}


/* -------------------------------------------------------------
 * Accept
 * ------------------------------------------------------------- */

static CyResult cyHttpAcceptClients(CyHttpServer *server) {
    for (
        unsigned int i = 0;
        i < CY_HTTP_MAX_ACCEPTS_PER_POLL;
        ++i
    ) {
        if (cyHttpGetFreeClient(server) == CY_HTTP_NO_FREE_CLIENT) {
            break;
        }

        const CySocket socket = accept(
            server->socket,
            nullptr,
            nullptr
        );

        if (socket == INVALID_SOCK) {
            const CySocketError error = cySocketGetError();

            if (error == CY_SOCKET_ERROR_WOULDBLOCK) {
                break;
            }

            if (
                error == CY_SOCKET_ERROR_INTR ||
                error == CY_SOCKET_ERROR_CONNABORTED ||
                error == CY_SOCKET_ERROR_NETDOWN ||
                error == CY_SOCKET_ERROR_NETUNREACH ||
                error == CY_SOCKET_ERROR_HOSTUNREACH
            ) {
                continue;
            }

            return CY_RESULT_ERROR_SOCKET;
        }

        if (cySocketSetNonBlocking(socket, true) != 0) {
            cySocketClose(socket);
            continue;
        }

        const size_t index = server->freeClientHead;
        CyHttpClient *client = &server->clients[index];

        server->freeClientHead = client->nextFree;

        client->socket = socket;
        client->state = CY_HTTP_CLIENT_READING;

        client->connectedAt = cyGetMonotonicTimeMs();
        client->lastActivity = client->connectedAt;

        client->received = 0;
        client->responseLength = 0;
        client->responseSent = 0;
        client->nextFree = CY_HTTP_NO_FREE_CLIENT;

        cyHttpParserInit(&client->parser);

        server->clientCount++;

        LOG_D("Accepted HTTP client: slot=%zu", index);
    }

    return CY_RESULT_OK;
}


/* -------------------------------------------------------------
 * Timeouts
 * ------------------------------------------------------------- */

static bool cyHttpClientTimedOut(
    const CyHttpClient *client,
    const uint64_t now
) {
    if (client->state == CY_HTTP_CLIENT_UNUSED) {
        return false;
    }

    if (
        client->parser.state == CY_HTTP_PARSER_REQUEST_LINE ||
        client->parser.state == CY_HTTP_PARSER_HEADERS
    ) {
        return now - client->connectedAt >=
            CY_HTTP_HEADER_TIMEOUT_MS;
    }

    return now - client->lastActivity >=
        CY_HTTP_REQUEST_TIMEOUT_MS;
}


/* -------------------------------------------------------------
 * Response sending
 * ------------------------------------------------------------- */

static CyHttpSendResult cyHttpFlushResponse(
    CyHttpClient *client
) {
    while (client->responseSent < client->responseLength) {
        const size_t remaining =
            client->responseLength - client->responseSent;

        int flags = 0;

#ifndef _WIN32
#ifdef MSG_NOSIGNAL
        flags |= MSG_NOSIGNAL;
#endif
#endif

        const int sent = send(
            client->socket,
            client->responseBuffer + client->responseSent,
            (int)remaining,
            flags
        );

        if (sent > 0) {
            client->responseSent += (size_t)sent;
            continue;
        }

        if (sent == 0) {
            return CY_HTTP_SEND_ERROR;
        }

        const CySocketError error = cySocketGetError();

        if (error == CY_SOCKET_ERROR_INTR) {
            continue;
        }

        if (error == CY_SOCKET_ERROR_WOULDBLOCK) {
            return CY_HTTP_SEND_PENDING;
        }

        return CY_HTTP_SEND_ERROR;
    }

    return CY_HTTP_SEND_COMPLETE;
}


/* -------------------------------------------------------------
 * Receive and parse
 * ------------------------------------------------------------- */

static CyHttpParseResult cyHttpReceiveClient(
    CyHttpClient *client
) {
    for (;;) {
        const size_t available =
            CY_HTTP_BUFFER_SIZE - client->received;

        if (available == 0) {
            return CY_HTTP_PARSE_ERROR;
        }

        const int received = recv(
            client->socket,
            client->requestBuffer + client->received,
            (int)available,
            0
        );

        if (received > 0) {
            client->received += (size_t)received;
            client->lastActivity = cyGetMonotonicTimeMs();

            const CyHttpParseResult result = cyHttpParserParse(
                &client->parser,
                client->requestBuffer,
                sizeof(client->requestBuffer),
                client->received
            );

            if (result != CY_HTTP_PARSE_INCOMPLETE) {
                return result;
            }

            continue;
        }

        if (received == 0) {
            return CY_HTTP_PARSE_ERROR;
        }

        const CySocketError error = cySocketGetError();

        if (error == CY_SOCKET_ERROR_INTR) {
            continue;
        }

        if (error == CY_SOCKET_ERROR_WOULDBLOCK) {
            return CY_HTTP_PARSE_INCOMPLETE;
        }

        return CY_HTTP_PARSE_ERROR;
    }
}


/* -------------------------------------------------------------
 * Server lifecycle
 * ------------------------------------------------------------- */

CyResult cyCreateHttpServer(
    CyHttpServer *server,
    const size_t clientCapacity
) {
    if (
        clientCapacity == 0 ||
        clientCapacity > SIZE_MAX / sizeof(CyHttpClient)
    ) {
        return CY_RESULT_ERROR_ARGUMENT;
    }

    const unsigned short port =
        server->port == 0
            ? CY_SERVER_PORT_HTTP
            : server->port;

    server->socket = INVALID_SOCK;
    server->clients = nullptr;
    server->clientCount = 0;
    server->clientCapacity = 0;
    server->requestCount = 0;
    server->freeClientHead = CY_HTTP_NO_FREE_CLIENT;
    server->pollCursor = 0;

    server->port = port;

    CyHttpClient *clients = malloc(
        clientCapacity * sizeof(CyHttpClient)
    );

    if (clients == nullptr) {
        return CY_RESULT_ERROR_ALLOC;
    }

    server->clients = clients;
    server->clientCapacity = clientCapacity;

    for (size_t i = 0; i < clientCapacity; ++i) {
        clients[i].socket = INVALID_SOCK;
        clients[i].state = CY_HTTP_CLIENT_UNUSED;

        clients[i].received = 0;
        clients[i].responseLength = 0;
        clients[i].responseSent = 0;

        clients[i].nextFree =
            i + 1 < clientCapacity
                ? i + 1
                : CY_HTTP_NO_FREE_CLIENT;
    }

    server->freeClientHead = 0;

    const CySocket sock = socket(
        AF_INET,
        SOCK_STREAM,
        IPPROTO_TCP
    );

    if (sock == INVALID_SOCK) {
        free(server->clients);
        server->clients = nullptr;
        server->clientCapacity = 0;
        server->freeClientHead = CY_HTTP_NO_FREE_CLIENT;

        return CY_RESULT_ERROR_SOCKET;
    }

    server->socket = sock;

    if (cySocketSetNonBlocking(sock, true) != 0) {
        cySocketClose(sock);
        free(server->clients);

        server->socket = INVALID_SOCK;
        server->clients = nullptr;
        server->clientCapacity = 0;
        server->freeClientHead = CY_HTTP_NO_FREE_CLIENT;

        return CY_RESULT_ERROR_SOCKET;
    }

    const struct sockaddr_in address = {
        .sin_family = AF_INET,
        .sin_port = htons(port),
        .sin_addr.s_addr = INADDR_ANY
    };

    if (
        bind(
            sock,
            (const struct sockaddr *)&address,
            sizeof(address)
        ) == SOCKET_ERROR
    ) {
        cySocketClose(sock);
        free(server->clients);

        server->socket = INVALID_SOCK;
        server->clients = nullptr;
        server->clientCapacity = 0;
        server->freeClientHead = CY_HTTP_NO_FREE_CLIENT;

        return CY_RESULT_ERROR_SOCKET;
    }

    if (listen(sock, SOMAXCONN) == SOCKET_ERROR) {
        cySocketClose(sock);
        free(server->clients);

        server->socket = INVALID_SOCK;
        server->clients = nullptr;
        server->clientCapacity = 0;
        server->freeClientHead = CY_HTTP_NO_FREE_CLIENT;

        return CY_RESULT_ERROR_SOCKET;
    }

    LOG_D("Started HTTP server: http://localhost:%u", (unsigned int)port);

    return CY_RESULT_OK;
}


void cyDestroyHttpServer(CyHttpServer *server) {
    for (size_t i = 0; i < server->clientCapacity; ++i) {
        CyHttpClient *client = &server->clients[i];

        if (client->state != CY_HTTP_CLIENT_UNUSED) {
            cySocketClose(client->socket);
            client->state = CY_HTTP_CLIENT_UNUSED;
        }
    }

    free(server->clients);
    server->clients = nullptr;

    server->clientCount = 0;
    server->clientCapacity = 0;
    server->freeClientHead = CY_HTTP_NO_FREE_CLIENT;
    server->pollCursor = 0;

    cySocketClose(server->socket);
    server->socket = INVALID_SOCK;
}


/* -------------------------------------------------------------
 * Public polling API
 * ------------------------------------------------------------- */

CyResult cyGetHttpRequest(
    CyHttpServer *server,
    CyHttpRequest **request
) {
    *request = nullptr;

    if (server->freeClientHead != CY_HTTP_NO_FREE_CLIENT) {
        const CyResult acceptResult = cyHttpAcceptClients(server);

        if (acceptResult != CY_RESULT_OK) {
            return acceptResult;
        }
    }

    if (server->clientCount == 0) {
        return CY_RESULT_OK;
    }

    const uint64_t now = cyGetMonotonicTimeMs();

    const size_t capacity = server->clientCapacity;
    const size_t start = server->pollCursor;

    for (size_t offset = 0; offset < capacity; ++offset) {
        const size_t index = (start + offset) % capacity;
        CyHttpClient *client = &server->clients[index];

        if (client->state == CY_HTTP_CLIENT_UNUSED) {
            continue;
        }

        if (client->state == CY_HTTP_CLIENT_PROCESSING) {
            continue;
        }

        if (cyHttpClientTimedOut(client, now)) {
            LOG_D("HTTP client timeout: slot=%zu", index);
            cyHttpDisconnectClient(server, client);
            continue;
        }

        if (client->state == CY_HTTP_CLIENT_WRITING) {
            const CyHttpSendResult result =
                cyHttpFlushResponse(client);

            if (result == CY_HTTP_SEND_COMPLETE || result == CY_HTTP_SEND_ERROR) {
                cyHttpDisconnectClient(server, client);
            }

            continue;
        }

        const CyHttpParseResult result =
            cyHttpReceiveClient(client);

        if (result == CY_HTTP_PARSE_ERROR) {
            LOG_D("Invalid HTTP request: slot=%zu", index);
            cyHttpDisconnectClient(server, client);
            continue;
        }

        if (result == CY_HTTP_PARSE_COMPLETE) {
            client->state = CY_HTTP_CLIENT_PROCESSING;
            server->requestCount++;

            *request = &client->parser.request;

            server->pollCursor =
                (index + 1) % capacity;

            return CY_RESULT_OK;
        }
    }

    server->pollCursor = (start + 1) % capacity;

    return CY_RESULT_OK;
}


/* -------------------------------------------------------------
 * Public response API
 * ------------------------------------------------------------- */

CyResult cySetHttpResponse(
    CyHttpServer *server,
    const CyHttpRequest *request,
    const CyHttpResponse *response
) {
    /*
     * The request is a member of:
     *
     * CyHttpClient
     *   -> CyHttpParser
     *       -> CyHttpRequest
     *
     * Recover the owning client without storing an extra pointer
     * in every request.
     */
    CyHttpClient *client = (CyHttpClient *)(
        (char *)request
        - offsetof(CyHttpClient, parser)
        - offsetof(CyHttpParser, request)
    );

    if (
        client->state != CY_HTTP_CLIENT_PROCESSING ||
        client->socket == INVALID_SOCK
    ) {
        return CY_RESULT_ERROR_ARGUMENT;
    }

    size_t bytesWritten = 0;

    const CyHttpSerializeResult serializeResult =
        cyHttpSerializeResponse(
            response,
            client->parser.request.method,
            client->responseBuffer,
            sizeof(client->responseBuffer),
            &bytesWritten
        );

    if (serializeResult != CY_HTTP_SERIALIZE_SUCCESS) {
        cyHttpDisconnectClient(server, client);

        return CY_RESULT_ERROR;
    }

    client->responseLength = bytesWritten;
    client->responseSent = 0;
    client->state = CY_HTTP_CLIENT_WRITING;
    client->lastActivity = cyGetMonotonicTimeMs();

    const CyHttpSendResult sendResult =
        cyHttpFlushResponse(client);

    if (sendResult == CY_HTTP_SEND_COMPLETE) {
        cyHttpDisconnectClient(server, client);
        return CY_RESULT_OK;
    }

    if (sendResult == CY_HTTP_SEND_ERROR) {
        cyHttpDisconnectClient(server, client);
        return CY_RESULT_ERROR_SOCKET;
    }

    return CY_RESULT_OK;
}
