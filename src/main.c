/*
 * Cymra Engine
 * Copyright (c) 2026
 */

#include <stdio.h>

#include "platform/cy_socket.h"

#define CYMRA_FAIL_M(_result, _format, _args...) {\
    result = _result;\
    fprintf(stderr, _format, ##_args);\
    goto cleanup;\
}

static constexpr int CYMRA_FAIL_SOCKET_INIT = 1;
static constexpr int CYMRA_FAIL_SOCKET_CREATE = 2;
static constexpr int CYMRA_FAIL_SOCKET_BIND = 3;
static constexpr int CYMRA_FAIL_SOCKET_LISTEN = 4;

static constexpr unsigned int PORT = 8080;

int main() {
    int result;

    CySocket server = INVALID_SOCK, client = INVALID_SOCK;
    if (cySocketInit() != 0) CYMRA_FAIL_M(CYMRA_FAIL_SOCKET_INIT, "Cymra socket init failed.\n")

    server = socket(AF_INET, SOCK_STREAM, IPPROTO_IP);

    if (server == INVALID_SOCK) CYMRA_FAIL_M(CYMRA_FAIL_SOCKET_CREATE, "Cymra socket creation failed.\n");

    {
        const struct sockaddr_in addr = {
            .sin_family = AF_INET,
            .sin_port = htons(PORT),
            .sin_addr.s_addr = INADDR_ANY
        };

        if (bind(server, (const struct sockaddr*)&addr, sizeof(struct sockaddr_in)) == SOCKET_ERROR)
            CYMRA_FAIL_M(CYMRA_FAIL_SOCKET_BIND, "Cymra socket bind failed.\n");
    }

    if (listen(server, 10) == SOCKET_ERROR) CYMRA_FAIL_M(CYMRA_FAIL_SOCKET_LISTEN, "Cymra socket listen failed.\n");

    printf("HTTP Server: http://localhost:%d\n", PORT);

    while (1) {
        client = accept(server, nullptr, nullptr);

        if (client == INVALID_SOCKET)
            continue;

        char buffer[4096] = {0};

        recv(client, buffer, sizeof(buffer) - 1, 0);

        printf("Request:\n%s\n", buffer);

        const char *html =
            "<html>"
            "<body>"
            "<h1>Hello from Windows!</h1>"
            "</body>"
            "</html>";

        char response[8192];

        const int len = snprintf(response, sizeof(response),
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/html; charset=utf-8\r\n"
            "Content-Length: %zu\r\n"
            "Connection: close\r\n"
            "\r\n"
            "%s",
            strlen(html), html);

        send(client, response, len, 0);

        closesocket(client);
    }

    cleanup:
    if (server != INVALID_SOCK) closesocket(server);
    if (cySocketCleanup() != 0) printf("Cymra socket cleanup failed.\n");
    return result;
}
