/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#include "http/cy_http_response.h"
#include "test.h"

#include <stdio.h>
#include <string.h>

/* ---------------------------------------------------------
 * Initialization
 * --------------------------------------------------------- */

static bool test_response_init() {
    CyHttpResponse response;

    cyHttpResponseInit(&response);

    CHECK(response.statusCode == 200);
    CHECK(response.headerCount == 0);
    CHECK(response.body.data == NULL);
    CHECK(response.body.length == 0);

    return true;
}

/* ---------------------------------------------------------
 * Status
 * --------------------------------------------------------- */

static bool test_response_set_status() {
    CyHttpResponse response;

    cyHttpResponseInit(&response);

    CHECK(cyHttpResponseSetStatus(&response, 201));
    CHECK(response.statusCode == 201);

    CHECK(cyHttpResponseSetStatus(&response, 404));
    CHECK(response.statusCode == 404);

    CHECK(cyHttpResponseSetStatus(&response, 500));
    CHECK(response.statusCode == 500);

    return true;
}

static bool test_response_set_invalid_status() {
    CyHttpResponse response;

    cyHttpResponseInit(&response);

    CHECK(!cyHttpResponseSetStatus(&response, 99));
    CHECK(!cyHttpResponseSetStatus(&response, 600));
    CHECK(response.statusCode == 200);

    return true;
}

/* ---------------------------------------------------------
 * Headers
 * --------------------------------------------------------- */

static bool test_response_add_header() {
    CyHttpResponse response;

    cyHttpResponseInit(&response);

    const CyString name = CY_STRING("Content-Type");
    const CyString value = CY_STRING("application/json");

    CHECK(cyHttpResponseAddHeader(&response, name, value));

    CHECK(response.headerCount == 1);

    CHECK(response.headers[0].name.length == name.length);
    CHECK(memcmp(
        response.headers[0].name.data,
        name.data,
        name.length
    ) == 0);

    CHECK(response.headers[0].value.length == value.length);
    CHECK(memcmp(
        response.headers[0].value.data,
        value.data,
        value.length
    ) == 0);

    return true;
}

static bool test_response_add_multiple_headers() {
    CyHttpResponse response;

    cyHttpResponseInit(&response);

    CHECK(cyHttpResponseAddHeader(
        &response,
        CY_STRING("Content-Type"),
        CY_STRING("application/json")
    ));

    CHECK(cyHttpResponseAddHeader(
        &response,
        CY_STRING("Cache-Control"),
        CY_STRING("no-cache")
    ));

    CHECK(response.headerCount == 2);

    return true;
}

static bool test_response_add_invalid_header_name() {
    CyHttpResponse response;

    cyHttpResponseInit(&response);

    CHECK(!cyHttpResponseAddHeader(
        &response,
        CY_STRING("Invalid Header"),
        CY_STRING("value")
    ));

    CHECK(!cyHttpResponseAddHeader(
        &response,
        CY_STRING(""),
        CY_STRING("value")
    ));

    CHECK(!cyHttpResponseAddHeader(
        &response,
        (CyString) { .data = NULL, .length = 4 },
        CY_STRING("value")
    ));

    CHECK(response.headerCount == 0);

    return true;
}

static bool test_response_add_invalid_header_value() {
    CyHttpResponse response;

    cyHttpResponseInit(&response);

    CHECK(!cyHttpResponseAddHeader(
        &response,
        CY_STRING("X-Test"),
        CY_STRING("value\r\nInjected: true")
    ));

    CHECK(!cyHttpResponseAddHeader(
        &response,
        CY_STRING("X-Test"),
        (CyString) { .data = NULL, .length = 5 }
    ));

    CHECK(response.headerCount == 0);

    return true;
}

static bool test_response_add_header_limit() {
    CyHttpResponse response;

    cyHttpResponseInit(&response);

    const CyString name = CY_STRING("X-Test");
    const CyString value = CY_STRING("value");

    for (size_t i = 0; i < CY_HTTP_MAX_RESPONSE_HEADERS; ++i) {
        CHECK(cyHttpResponseAddHeader(&response, name, value));
    }

    CHECK(response.headerCount == CY_HTTP_MAX_RESPONSE_HEADERS);

    CHECK(!cyHttpResponseAddHeader(&response, name, value));

    CHECK(response.headerCount == CY_HTTP_MAX_RESPONSE_HEADERS);

    return true;
}

/* ---------------------------------------------------------
 * Body
 * --------------------------------------------------------- */

static bool test_response_set_body() {
    CyHttpResponse response;

    cyHttpResponseInit(&response);

    constexpr char body[] = "{\"ok\":true}";

    CHECK(cyHttpResponseSetBody(
        &response,
        CY_STRING(body)
    ));

    CHECK(response.body.data == body);
    CHECK(response.body.length == sizeof(body) - 1);

    return true;
}

static bool test_response_set_empty_body() {
    CyHttpResponse response;

    cyHttpResponseInit(&response);

    CHECK(cyHttpResponseSetBody(
        &response,
        (CyString) {
            .data = NULL,
            .length = 0
        }
    ));

    CHECK(response.body.data == NULL);
    CHECK(response.body.length == 0);

    return true;
}

static bool test_response_set_invalid_body() {
    CyHttpResponse response;

    cyHttpResponseInit(&response);

    CHECK(!cyHttpResponseSetBody(
        &response,
        (CyString) {
            .data = NULL,
            .length = 10
        }
    ));

    CHECK(response.body.length == 0);

    return true;
}

/* ---------------------------------------------------------
 * Serialization
 * --------------------------------------------------------- */

static bool test_serialize_simple_response() {
    CyHttpResponse response;

    cyHttpResponseInit(&response);

    char buffer[256];
    size_t bytesWritten = 0;

    const CyHttpSerializeResult result = cyHttpSerializeResponse(
        &response,
        buffer,
        sizeof(buffer),
        &bytesWritten
    );

    constexpr char expected[] =
        "HTTP/1.1 200\r\n"
        "Content-Length: 0\r\n"
        "\r\n";

    CHECK(result == CY_HTTP_SERIALIZE_SUCCESS);
    CHECK(bytesWritten == sizeof(expected) - 1);
    CHECK(memcmp(buffer, expected, bytesWritten) == 0);

    return true;
}

static bool test_serialize_response_with_body() {
    CyHttpResponse response;

    cyHttpResponseInit(&response);

    CHECK(cyHttpResponseSetStatus(&response, 201));

    CHECK(cyHttpResponseAddHeader(
        &response,
        CY_STRING("Content-Type"),
        CY_STRING("application/json")
    ));

    constexpr char body[] = "{\"ok\":true}";

    CHECK(cyHttpResponseSetBody(
        &response,
        (CyString) {
            .data = body,
            .length = sizeof(body) - 1
        }
    ));

    char buffer[256];
    size_t bytesWritten = 0;

    CHECK(cyHttpSerializeResponse(
        &response,
        buffer,
        sizeof(buffer),
        &bytesWritten
    ) == CY_HTTP_SERIALIZE_SUCCESS);

    constexpr char expected[] =
        "HTTP/1.1 201\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: 11\r\n"
        "\r\n"
        "{\"ok\":true}";

    CHECK(bytesWritten == sizeof(expected) - 1);
    CHECK(memcmp(buffer, expected, bytesWritten) == 0);

    return true;
}

static bool test_serialize_binary_body() {
    CyHttpResponse response;

    cyHttpResponseInit(&response);

    constexpr char body[] = {
        'A',
        '\0',
        'B',
        (char)0xff
    };

    CHECK(cyHttpResponseSetBody(
        &response,
        (CyString) {
            .data = body,
            .length = sizeof(body)
        }
    ));

    char buffer[128];
    size_t bytesWritten = 0;

    CHECK(cyHttpSerializeResponse(
        &response,
        buffer,
        sizeof(buffer),
        &bytesWritten
    ) == CY_HTTP_SERIALIZE_SUCCESS);

    constexpr char expectedHeader[] =
        "HTTP/1.1 200\r\n"
        "Content-Length: 4\r\n"
        "\r\n";

    constexpr size_t headerLength = sizeof(expectedHeader) - 1;

    CHECK(bytesWritten == headerLength + sizeof(body));
    CHECK(memcmp(buffer, expectedHeader, headerLength) == 0);
    CHECK(memcmp(buffer + headerLength, body, sizeof(body)) == 0);

    return true;
}

static bool test_serialize_content_length_header_rejected() {
    CyHttpResponse response;

    cyHttpResponseInit(&response);

    CHECK(cyHttpResponseAddHeader(
        &response,
        CY_STRING("Content-Length"),
        CY_STRING("10")
    ));

    char buffer[128];
    size_t bytesWritten = 123;

    CHECK(cyHttpSerializeResponse(
        &response,
        buffer,
        sizeof(buffer),
        &bytesWritten
    ) == CY_HTTP_SERIALIZE_ERROR_INVALID_RESPONSE);

    CHECK(bytesWritten == 0);

    return true;
}

static bool test_serialize_buffer_too_small() {
    CyHttpResponse response;

    cyHttpResponseInit(&response);

    char buffer[8];
    size_t bytesWritten = 123;

    CHECK(cyHttpSerializeResponse(
        &response,
        buffer,
        sizeof(buffer),
        &bytesWritten
    ) == CY_HTTP_SERIALIZE_ERROR_BUFFER_TOO_SMALL);

    CHECK(bytesWritten == 0);

    return true;
}

static bool test_serialize_invalid_arguments() {
    CyHttpResponse response;

    cyHttpResponseInit(&response);

    char buffer[128];
    size_t bytesWritten = 123;

    CHECK(cyHttpSerializeResponse(
        nullptr,
        buffer,
        sizeof(buffer),
        &bytesWritten
    ) == CY_HTTP_SERIALIZE_ERROR_INVALID_ARGUMENT);

    CHECK(bytesWritten == 0);

    CHECK(cyHttpSerializeResponse(
        &response,
        nullptr,
        sizeof(buffer),
        &bytesWritten
    ) == CY_HTTP_SERIALIZE_ERROR_INVALID_ARGUMENT);

    CHECK(cyHttpSerializeResponse(
        &response,
        buffer,
        sizeof(buffer),
        nullptr
    ) == CY_HTTP_SERIALIZE_ERROR_INVALID_ARGUMENT);

    return true;
}

static bool test_serialize_invalid_response() {
    CyHttpResponse response;

    cyHttpResponseInit(&response);

    response.statusCode = 99;

    char buffer[128];
    size_t bytesWritten = 123;

    CHECK(cyHttpSerializeResponse(
        &response,
        buffer,
        sizeof(buffer),
        &bytesWritten
    ) == CY_HTTP_SERIALIZE_ERROR_INVALID_RESPONSE);

    CHECK(bytesWritten == 0);

    return true;
}

int main() {
    TEST(response_init);

    TEST(response_set_status);
    TEST(response_set_invalid_status);

    TEST(response_add_header);
    TEST(response_add_multiple_headers);
    TEST(response_add_invalid_header_name);
    TEST(response_add_invalid_header_value);
    TEST(response_add_header_limit);

    TEST(response_set_body);
    TEST(response_set_empty_body);
    TEST(response_set_invalid_body);

    TEST(serialize_simple_response);
    TEST(serialize_response_with_body);
    TEST(serialize_binary_body);
    TEST(serialize_content_length_header_rejected);
    TEST(serialize_buffer_too_small);
    TEST(serialize_invalid_arguments);
    TEST(serialize_invalid_response);

    printTestResults();

    return testsFailed == 0 ? 0 : 1;
}
