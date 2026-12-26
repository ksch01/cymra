/*
 * Cymra Engine
 * Copyright (c) 2026
 */

#include <stdio.h>
#include <stddef.h>

#include "server/cy_http_server.h"

#include "util/cy_log.h"
#include "util/cy_time.h"

#define CY_CONTAINER_OF(ptr, type, member) ((type*)((char*)(ptr) - offsetof(type, member)))

#ifndef CY_HTTP_HEADER_TIMEOUT_MS
#define CY_HTTP_HEADER_TIMEOUT_MS  5000
#endif

#ifndef CY_HTTP_REQUEST_TIMEOUT_MS
#define CY_HTTP_REQUEST_TIMEOUT_MS 30000
#endif

CyResult cyCreateHttpServer(CyHttpServer *server, const size_t clientCapacity) {
    if (clientCapacity > CY_HTTP_MAX_SERVER_CLIENT_CAPACITY) return 1;
    server->clients = malloc(clientCapacity * sizeof(CyHttpClient));
    if (server->clients == nullptr) return CY_RESULT_ERROR_ALLOC;
    server->clientCapacity = clientCapacity;

    if (server->port == 0) server->port = CY_SERVER_PORT_HTTP;

    server->socket = socket(AF_INET, SOCK_STREAM, IPPROTO_IP);

    if (server->socket == INVALID_SOCK) {
        free(server->clients);
        server->clients = nullptr;
        return CY_RESULT_ERROR_SOCKET;
    }

    if (cySocketSetNonBlocking(server->socket, 1) != 0) {
        free(server->clients);
        server->clients = nullptr;
        cySocketClose(server->socket);
        return CY_RESULT_ERROR_SOCKET;
    }

    const struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(server->port),
        .sin_addr.s_addr = INADDR_ANY
    };

    if (bind(server->socket, (const struct sockaddr*)&addr, sizeof(struct sockaddr_in)) == SOCKET_ERROR) {
        free(server->clients);
        server->clients = nullptr;
        cySocketClose(server->socket);
        return CY_RESULT_ERROR_SOCKET;
    }

    if (listen(server->socket, SOMAXCONN) == SOCKET_ERROR) {
        free(server->clients);
        server->clients = nullptr;
        cySocketClose(server->socket);
        return CY_RESULT_ERROR_SOCKET;
    }

    LOG_D("Started HTTP Server: http://localhost:%d", server->port);

    return CY_RESULT_OK;
}

static size_t cyGetFreeClientIndex(const CyHttpServer *server) {
    for (size_t i = 0; i < server->clientCapacity; i++) {
        if (server->clients[i].status == CY_HTTP_CLIENT_STATUS_UNUSED) return i;
    }
    return SIZE_MAX;
}

static CyResult cyAcceptClients(CyHttpServer* server) {
    for (unsigned int i = 0; i < CY_HTTP_MAX_ACCEPTS_PER_POLL; i++) {
        const CySocket socket = accept(server->socket, nullptr, nullptr);

        if (socket == INVALID_SOCK) {
            const CySocketError socketError = cySocketGetError();

            if (socketError == CY_SOCKET_ERROR_WOULDBLOCK) break;

            if (
                socketError == CY_SOCKET_ERROR_INTR ||
                socketError == CY_SOCKET_ERROR_CONNABORTED ||
                socketError == CY_SOCKET_ERROR_NETDOWN ||
                socketError == CY_SOCKET_ERROR_NETUNREACH ||
                socketError == CY_SOCKET_ERROR_HOSTUNREACH
            ) continue;

            return CY_RESULT_ERROR_SOCKET;
        }

        if (cySocketSetNonBlocking(socket, 1) != 0) {
            cySocketClose(socket);
            continue;
        }

        const size_t clientIndex = cyGetFreeClientIndex(server);
        CyHttpClient* client = &server->clients[clientIndex];
        client->socket = socket;
        client->status = CY_HTTP_CLIENT_STATUS_CONNECTED;
        client->timestamp = cyGetMonotonicTimeMs();
        server->clientCount++;

        LOG_D("Accepted client: slot: %llu socket: %llu", clientIndex, socket);

        if (server->clientCount == server->clientCapacity) break;
    }

    return CY_RESULT_OK;
}

static void cyDisconnectClient(CyHttpServer* server, CyHttpClient* client) {
    if (client->status == CY_HTTP_CLIENT_STATUS_UNUSED)
        return;

    LOG_D("Client disconnected: socket=%d received=%zu", client->socket, client->received);

    cySocketClose(client->socket);

    client->socket = INVALID_SOCK;
    client->status = CY_HTTP_CLIENT_STATUS_UNUSED;
    client->received = 0;

    server->clientCount--;
}

static size_t cyGetHttpHeaderSize(const char* buffer, const size_t limit) {
    if (limit < 4) {
        return 0;
    }

    size_t headerLimit;
    if (limit > CY_HTTP_MAX_REQUEST_HEADER_SIZE - 3) headerLimit = CY_HTTP_MAX_REQUEST_HEADER_SIZE - 3;
    else headerLimit = limit - 3;

    for (size_t i = 0; i < headerLimit; i++) {
        if (
            buffer[i] == '\r' &&
            buffer[i + 1] == '\n' &&
            buffer[i + 2] == '\r' &&
            buffer[i + 3] == '\n'
        ) return i + 4;
    }

    if (headerLimit == CY_HTTP_MAX_REQUEST_HEADER_SIZE - 3) return SIZE_MAX;

    return 0;
}

static char cyNext(char** buffer, const char* end) {
    if (*buffer >= end) return 0;
    return *(*buffer)++;
}

static bool cySpace(char** buffer, const char* end) {
    if (*buffer >= end) return false;
    return *(*buffer)++ == ' ';
}

static bool cyWhiteD (char** buffer) {
    const bool value = **buffer == ' ' || **buffer == '\t';
    (*buffer)++;
    return value;
}

static bool cyWhiteR (char** buffer) {
    const bool value = **buffer == ' ' || **buffer == '\t';
    (*buffer)--;
    return value;
}

static bool cyLineBreak(char** buffer, const char* end) {
    if (*buffer >= end - 1) return false;
    return *(*buffer)++ == '\r' && *(*buffer)++ == '\n';
}

static CyHttpRequestMethod cyParseHttpHeaderMethod(char** buffer, const char* end) {
    char c = cyNext(buffer, end);
    switch (c) {
#ifdef CY_DETECT_HTTP_REQUEST_METHOD_GET
        case 'G':
            if (
                cyNext(buffer, end) == 'E' &&
                cyNext(buffer, end) == 'T' &&
                cySpace(buffer, end)
            ) return CY_HTTP_REQUEST_METHOD_GET;
            return CY_HTTP_REQUEST_METHOD_INVALID;
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_QUERY
        case 'Q':
            if (
                cyNext(buffer, end) == 'U' &&
                cyNext(buffer, end) == 'E' &&
                cyNext(buffer, end) == 'R' &&
                cyNext(buffer, end) == 'Y' &&
                cySpace(buffer, end)
            ) return CY_HTTP_REQUEST_METHOD_QUERY;
            return CY_HTTP_REQUEST_METHOD_INVALID;
#endif

#if defined(CY_DETECT_HTTP_REQUEST_METHOD_POST) || defined(CY_DETECT_HTTP_REQUEST_METHOD_PUT) || defined(CY_DETECT_HTTP_REQUEST_METHOD_PATCH)
        case 'P':
            c = cyNext(buffer, end);
            switch (c) {
#ifdef CY_DETECT_HTTP_REQUEST_METHOD_POST
                case 'O':
                    if (
                        cyNext(buffer, end) == 'S' &&
                        cyNext(buffer, end) == 'T' &&
                        cySpace(buffer, end)
                    ) return CY_HTTP_REQUEST_METHOD_POST;
                    return CY_HTTP_REQUEST_METHOD_INVALID;
#endif
#ifdef CY_DETECT_HTTP_REQUEST_METHOD_PUT
                case 'U':
                    if (
                        cyNext(buffer, end) == 'T' &&
                        cySpace(buffer, end)
                    ) return CY_HTTP_REQUEST_METHOD_PUT;
                    return CY_HTTP_REQUEST_METHOD_INVALID;
#endif
#ifdef CY_DETECT_HTTP_REQUEST_METHOD_PATCH
                case 'A':
                    if (
                        cyNext(buffer, end) == 'T' &&
                        cyNext(buffer, end) == 'C' &&
                        cyNext(buffer, end) == 'H' &&
                        cySpace(buffer, end)
                    ) return CY_HTTP_REQUEST_METHOD_PATCH;
                    return CY_HTTP_REQUEST_METHOD_INVALID;
#endif
                default:
                    return CY_HTTP_REQUEST_METHOD_INVALID;
            }
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_DELETE
        case 'D':
            if (
                cyNext(buffer, end) == 'E' &&
                cyNext(buffer, end) == 'L' &&
                cyNext(buffer, end) == 'E' &&
                cyNext(buffer, end) == 'T' &&
                cyNext(buffer, end) == 'E' &&
                cySpace(buffer, end)
            ) return CY_HTTP_REQUEST_METHOD_DELETE;
            return CY_HTTP_REQUEST_METHOD_INVALID;
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_HEAD
        case 'H':
            if (
                cyNext(buffer, end) == 'E' &&
                cyNext(buffer, end) == 'A' &&
                cyNext(buffer, end) == 'D' &&
                cySpace(buffer, end)
            ) return CY_HTTP_REQUEST_METHOD_HEAD;
            return CY_HTTP_REQUEST_METHOD_INVALID;
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_CONNECT
        case 'C':
            if (
                cyNext(buffer, end) == 'O' &&
                cyNext(buffer, end) == 'N' &&
                cyNext(buffer, end) == 'N' &&
                cyNext(buffer, end) == 'E' &&
                cyNext(buffer, end) == 'C' &&
                cyNext(buffer, end) == 'T' &&
                cySpace(buffer, end)
            ) return CY_HTTP_REQUEST_METHOD_CONNECT;
            return CY_HTTP_REQUEST_METHOD_INVALID;
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_OPTIONS
        case 'O':
            if (
                cyNext(buffer, end) == 'P' &&
                cyNext(buffer, end) == 'T' &&
                cyNext(buffer, end) == 'I' &&
                cyNext(buffer, end) == 'O' &&
                cyNext(buffer, end) == 'N' &&
                cyNext(buffer, end) == 'S' &&
                cySpace(buffer, end)
            ) return CY_HTTP_REQUEST_METHOD_OPTIONS;
            return CY_HTTP_REQUEST_METHOD_INVALID;
#endif

#ifdef CY_DETECT_HTTP_REQUEST_METHOD_TRACE
        case 'T':
            if (
                cyNext(buffer, end) == 'R' &&
                cyNext(buffer, end) == 'A' &&
                cyNext(buffer, end) == 'C' &&
                cyNext(buffer, end) == 'E' &&
                cySpace(buffer, end)
            ) return CY_HTTP_REQUEST_METHOD_HEAD;
            return CY_HTTP_REQUEST_METHOD_INVALID;
#endif

        default:
            return CY_HTTP_REQUEST_METHOD_INVALID;
    }
}

static size_t cyParseHttpHeaderTarget(char** buffer, const char* end) {
    size_t length = 0;
    char c = cyNext(buffer, end);

    while (c != ' ') {
        if (++length > CY_HTTP_MAX_REQUEST_TARGET_SIZE) return SIZE_MAX;

        if (
            c == 0 ||
            c == '\r' ||
            c == '\n'
        ) return SIZE_MAX;

        c = cyNext(buffer, end);
    }

    return length;
}

static CyHttpProtocol cyParseHttpHeaderProtocol(char** buffer, const char* end) {
    if (
        cyNext(buffer, end) == 'H' &&
        cyNext(buffer, end) == 'T' &&
        cyNext(buffer, end) == 'T' &&
        cyNext(buffer, end) == 'P' &&
        cyNext(buffer, end) == '/' &&
        cyNext(buffer, end) == '1' &&
        cyNext(buffer, end) == '.'
    ) {
        const char c = cyNext(buffer, end);
        switch (c) {
            case '1':
                return CY_HTTP_PROTOCOL_1_1;
            case '0':
                return CY_HTTP_PROTOCOL_1_0;
            default:
        }
    }

    return CY_HTTP_PROTOCOL_INVALID;
}

static size_t cyParseHttpLineLength(char** buffer, const char* end) {
    size_t length = 1;

    char c = cyNext(buffer, end);

    while (true) {
        if (c == 0) return 0;

        if (c == '\r') {
            c = cyNext(buffer, end);
            if (c == 0) return 0;
            if (c == '\n') return ++length;
        } else c = cyNext(buffer, end);
        length++;
    }
}

static size_t cyParseUInt(const char* s, const char* end) {
    size_t value = 0;
    while (s <= end) {
        if (*s < '0' || *s > '9') return SIZE_MAX;

        const size_t digit = (size_t)(*s - '0');

        if (value > (CY_HTTP_MAX_REQUEST_BODY_SIZE - digit) / 10) return SIZE_MAX;

        value = value * 10 + digit;
        s++;
    }
    return value;
}

static size_t cyParseHttpContentLength(const CyHttpRequest* requestHeader, const char* end) {
    for (size_t i = requestHeader->headerCount - 1; i < SIZE_MAX; i--) {
        char* buffer = requestHeader->headers[i];
        char** bufferP = &buffer;

        char c;
        if (
            ((c = cyNext(bufferP, end)) == 'C' || c == 'c') &&
            ((c = cyNext(bufferP, end)) == 'O' || c == 'o') &&
            ((c = cyNext(bufferP, end)) == 'N' || c == 'n') &&
            ((c = cyNext(bufferP, end)) == 'T' || c == 't') &&
            ((c = cyNext(bufferP, end)) == 'E' || c == 'e') &&
            ((c = cyNext(bufferP, end)) == 'N' || c == 'n') &&
            ((c = cyNext(bufferP, end)) == 'T' || c == 't') &&
            cyNext(bufferP, end) == '-' &&
            ((c = cyNext(bufferP, end)) == 'L' || c == 'l') &&
            ((c = cyNext(bufferP, end)) == 'E' || c == 'e') &&
            ((c = cyNext(bufferP, end)) == 'N' || c == 'n') &&
            ((c = cyNext(bufferP, end)) == 'G' || c == 'g') &&
            ((c = cyNext(bufferP, end)) == 'T' || c == 't') &&
            ((c = cyNext(bufferP, end)) == 'H' || c == 'h') &&
            cyNext(bufferP, end) == ':'
        ) {
            while (cyWhiteD(bufferP)) {}
            const char* value = *bufferP;

            const size_t lineLength = cyParseHttpLineLength(bufferP, end);
            if (lineLength == 0) return 0;

            *bufferP -= 3;
            while (cyWhiteR(bufferP)) {}
            const char* valueEnd = *bufferP;

            return cyParseUInt(value, valueEnd);
        }
    }

    return 0;
}

static bool cyParseHttpHeaderStr(CyHttpRequest* requestHeader, char* buffer, const size_t limit) {
    char** bufferP = &buffer;
    const char* end = buffer + limit;

    requestHeader->method = cyParseHttpHeaderMethod(bufferP, end);
    if (requestHeader->method == CY_HTTP_REQUEST_METHOD_INVALID) return false;

    requestHeader->target = buffer;
    requestHeader->targetLength = cyParseHttpHeaderTarget(bufferP, end);
    if (requestHeader->targetLength == SIZE_MAX) return false;

    requestHeader->protocol = cyParseHttpHeaderProtocol(bufferP, end);
    if (requestHeader->protocol == CY_HTTP_PROTOCOL_INVALID) return false;

    if (!cyLineBreak(bufferP, end)) return false;

    requestHeader->headers[0] = *bufferP;
    requestHeader->headerCount = 1;
    for (size_t i = 1; i < CY_HTTP_MAX_REQUEST_HEADERS; i++) {
        const size_t headerSize = cyParseHttpLineLength(bufferP, end);
        if (headerSize == 0) break;
        requestHeader->headers[i] = *bufferP;
        requestHeader->headerCount++;
    }

    if (
        requestHeader->headerCount == CY_HTTP_MAX_REQUEST_HEADERS &&
        !cyLineBreak(bufferP, end)
    ) return false;

    requestHeader->contentLength = cyParseHttpContentLength(requestHeader, end);
    if (requestHeader->contentLength == SIZE_MAX) return false;

    return true;
}

static bool cyPrepareRequest(CyHttpClient* client) {
    return true;
}

static CyResult cyReceiveClientData(CyHttpServer* server, CyHttpRequest** requestHeader) {
    if (server->clientCount == 0) return CY_RESULT_OK;

    const uint64_t now = cyGetMonotonicTimeMs();

    CyHttpRequest* request = nullptr;

    for (size_t i = 0; i < server->clientCapacity; i++) {
        CyHttpClient* client = &server->clients[i];

        switch (client->status) {
            case CY_HTTP_CLIENT_STATUS_CONNECTED:
                break;
            case CY_HTTP_CLIENT_STATUS_READY:
                if (request == nullptr) request = &client->request;
            default:
                continue;
        }

        if (now - client->timestamp >= CY_HTTP_REQUEST_TIMEOUT_MS) {
            LOG_D("Request timeout: socket=%u received=%zu", client->socket, client->received);
            cyDisconnectClient(server, client);
            continue;
        }

        const size_t available = CY_HTTP_BUFFER_SIZE - 1 - client->received;
        if (available == 0) {
            cyDisconnectClient(server, client);
            continue;
        }

        const int received = recv(
            client->socket,
            client->buffer + client->received,
            (int)available,
            0
        );

        if (received > 0) {
            client->received += (size_t)received;
            client->buffer[client->received] = '\0';

            const size_t headerSize = cyGetHttpHeaderSize(client->buffer, client->received);

            if (headerSize == SIZE_MAX) {
                cyDisconnectClient(server, client);
                continue;
            }

            if (headerSize == 0) {
                continue;
            }

            if (!cyParseHttpHeaderStr(&client->request, client->buffer, headerSize)) {
                cyDisconnectClient(server, client);
                continue;
            }

            LOG_D("Request:");
            LOG_D("\tMethod: %s", CY_HTTP_REQUEST_METHOD_STR[client->request.method]);
            LOG_D("\tProtoc: %s", CY_HTTP_PROTOCOL_STR[client->request.protocol]);
            LOG_D("\tHeader (%llu)", client->request.headerCount);
            LOG_D("\tContent Length: %llu", client->request.contentLength);

            if (client->received - headerSize >= client->request.contentLength) {
                if (cyPrepareRequest(client)) {
                    client->status = CY_HTTP_CLIENT_STATUS_READY;
                    if (request == nullptr) request = &client->request;
                } else {
                    cyDisconnectClient(server, client);
                }
            }
            continue;
        }

        if (received == 0) {
            cyDisconnectClient(server, client);
            continue;
        }

        const CySocketError error = cySocketGetError();

        if (
            error == CY_SOCKET_ERROR_WOULDBLOCK ||
            error == CY_SOCKET_ERROR_INTR
        )
            continue;

        cyDisconnectClient(server, client);
    }

    *requestHeader = request;

    return CY_RESULT_OK;
}

CyResult cyGetHttpRequest(CyHttpServer* server, CyHttpRequest** request) {
    if (server->clientCount < server->clientCapacity) {
        if (cyAcceptClients(server) != CY_RESULT_OK) return CY_RESULT_ERROR;
    }

    if (cyReceiveClientData(server, request) != CY_RESULT_OK) return CY_RESULT_ERROR;

    return 0;
}

int cySetHttpResponse(CyHttpServer* server, const CyHttpRequest* request, const CyHttpResponse* response) {
    unsigned int pointer = 9;
    char responseBuffer[4096];

    memcpy(responseBuffer, "HTTP/1.1 ", 9);

    const char* codeStr = CY_HTTP_RESPONSE_CODE_STR[response->code];
    unsigned int len = strlen(codeStr);
    memcpy(responseBuffer + pointer, codeStr,  len);
    pointer += len;

    responseBuffer[pointer++] = '\r';
    responseBuffer[pointer++] = '\n';

    for (unsigned int i = 0; i < response->headerCount; i++) {
        len = strlen(response->headers[i]);
        memcpy(responseBuffer + pointer, response->headers[i], len);
        pointer += len;

        responseBuffer[pointer++] = '\r';
        responseBuffer[pointer++] = '\n';
    }

    if (response->bodySize > 0) {
        len = snprintf(responseBuffer + pointer, sizeof(responseBuffer) - pointer, "Content-Length: %llu\r\n\r\n%s", response->bodySize, response->body);
        pointer += len;
    }

    CyHttpClient* client = CY_CONTAINER_OF(request, CyHttpClient, request);

    if (send(
        client->socket,
        responseBuffer,
        (int)pointer,
        0) != 0
    ) {
        cyDisconnectClient(server, client);
        return 1;
    }

    cyDisconnectClient(server, client);
    return 0;
}
