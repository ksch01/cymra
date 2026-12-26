/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>

#include "util/cy_log.h"
#include "server/cy_server.h"
#include "server/cy_http_server.h"
#include "platform/cy_socket.h"

#ifndef CYMRA_HTTP_CLIENT_CAPACITY
#define CYMRA_HTTP_CLIENT_CAPACITY 32
#endif

#define CYMRA_FAIL_M(_result, _format, _args...) {\
    result = _result;\
    LOG_E(_format, ##_args);\
    goto cleanup;\
}

static constexpr int CYMRA_FAIL_SERVER_INIT = 1;
static constexpr int CYMRA_FAIL_SERVER_CREATE = 2;

int main() {
    int result;

    CyHttpServer server = {};
    if (cyServerInit() != 0) CYMRA_FAIL_M(CYMRA_FAIL_SERVER_INIT, "Cymra server init failed.\n");

    if (cyCreateHttpServer(&server, CYMRA_HTTP_CLIENT_CAPACITY) != 0) CYMRA_FAIL_M(CYMRA_FAIL_SERVER_CREATE, "Cymra server create failed.\n");

    CyHttpRequest* request = nullptr;

    char* headers[] = {
        "Content-Type: text/html; charset=utf-8",
        "Connection: close"
    };
    CyHttpResponse response = {
        .code = CY_HTTP_RESPONSE_CODE_OK,
        .headers = headers,
        .headerCount = sizeof(headers) / sizeof(char*),
    };

    while (true) {
        if (cyGetHttpRequest(&server, &request) != CY_RESULT_OK) {
            result = -1;
            break;
        }

        if (request != nullptr) {
            response.code = CY_HTTP_RESPONSE_CODE_OK;

            response.body =
                "<html>"
                "<body>"
                "<h1>Hello World!?</h1>"
                "</body>"
                "</html>";
            response.bodySize = strlen(response.body);

            cySetHttpResponse(&server, request, &response);
        }
    }

    cleanup:
    cyDestroyHttpServer(&server);
    if (cySocketCleanup() != 0) LOG_W("Cymra socket cleanup failed.\n");
    return result;
}
