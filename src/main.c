/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#include <stddef.h>

#include "util/cy_log.h"
#include "util/cy_result.h"

#include "server/cy_server.h"
#include "server/cy_http_server.h"

#include "platform/cy_socket.h"

#ifndef CYMRA_HTTP_CLIENT_CAPACITY
#define CYMRA_HTTP_CLIENT_CAPACITY 32
#endif

#define CYMRA_FAIL_M(_result, _format, ...) { \
    result = _result; \
    LOG_E(_format, ##__VA_ARGS__); \
    goto cleanup; \
}

static constexpr int CYMRA_FAIL_SERVER_INIT = 1;
static constexpr int CYMRA_FAIL_SERVER_CREATE = 2;

int main() {
    int result = 0;
    bool serverCreated = false;

    CyHttpServer server = {};

    if (cyServerInit() != 0) {
        CYMRA_FAIL_M(
            CYMRA_FAIL_SERVER_INIT,
            "Cymra server init failed.\n"
        );
    }

    if (
        cyCreateHttpServer(
            &server,
            CYMRA_HTTP_CLIENT_CAPACITY
        ) != CY_RESULT_OK
    ) {
        CYMRA_FAIL_M(
            CYMRA_FAIL_SERVER_CREATE,
            "Cymra server create failed.\n"
        );
    }

    serverCreated = true;

    static constexpr char html[] =
        "<html>"
        "<body>"
        "<h1>Hello World!?</h1>"
        "</body>"
        "</html>";

    static constexpr char contentType[] =
        "text/html; charset=utf-8";

    static constexpr char connection[] = "close";

    CyHttpRequest *request = nullptr;

    while (true) {
        if (cyGetHttpRequest(&server, &request) != CY_RESULT_OK) {
            result = -1;
            break;
        }

        if (request == nullptr) {
            continue;
        }

        CyHttpResponse response;
        cyHttpResponseInit(&response);

        if (!cyHttpResponseSetStatus(&response, 200)) {
            LOG_E("Failed to set HTTP response status.\n");
            result = -1;
            break;
        }

        if (
            !cyHttpResponseAddHeader(
                &response,
                CY_STRING("Content-Type"),
                CY_STRING(contentType)
            ) ||
            !cyHttpResponseAddHeader(
                &response,
                CY_STRING("Connection"),
                CY_STRING(connection)
            )
        ) {
            LOG_E("Failed to add HTTP response headers.\n");
            result = -1;
            break;
        }

        if (
            !cyHttpResponseSetBody(
                &response,
                CY_STRING(html)
            )
        ) {
            LOG_E("Failed to set HTTP response body.\n");
            result = -1;
            break;
        }

        if (
            cySetHttpResponse(
                &server,
                request,
                &response
            ) != CY_RESULT_OK
        ) {
            LOG_E("Failed to send HTTP response.\n");
            result = -1;
            break;
        }
    }

cleanup:
    if (serverCreated) {
        cyDestroyHttpServer(&server);
    }

    if (cySocketCleanup() != 0) {
        LOG_W("Cymra socket cleanup failed.\n");
    }

    return result;
}