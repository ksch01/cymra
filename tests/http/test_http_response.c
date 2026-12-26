/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#include "test.h"
#include "http/cy_http_response.h"

#include <string.h>

#define BUFFER_SIZE 1024

static bool test_serialize_simple_response() {
    CyHttpResponse response;
    cyHttpResponseInit(&response);

    char buffer[BUFFER_SIZE];
    size_t bytesWritten = 0;

    const CyHttpSerializeResult result = cyHttpSerializeResponse(
        &response,
        CY_HTTP_METHOD_GET,
        buffer,
        sizeof(buffer),
        &bytesWritten
    );

    CHECK(result == CY_HTTP_SERIALIZE_SUCCESS);

    const char* expected =
        "HTTP/1.1 200 OK\r\n"
        "Content-Length: 0\r\n"
        "\r\n";

    CHECK(bytesWritten == strlen(expected));
    CHECK(memcmp(buffer, expected, bytesWritten) == 0);

    return true;
}

static bool test_serialize_response_with_body() {
    CyHttpResponse response;
    cyHttpResponseInit(&response);

    const CyString body = {
        .data = "Hello, Cymra!",
        .length = 13
    };

    CHECK(cyHttpResponseSetBody(&response, body));

    char buffer[BUFFER_SIZE];
    size_t bytesWritten = 0;

    CHECK(cyHttpSerializeResponse(
        &response, CY_HTTP_METHOD_GET,
        buffer, sizeof(buffer), &bytesWritten
    ) == CY_HTTP_SERIALIZE_SUCCESS);

    const char* expected =
        "HTTP/1.1 200 OK\r\n"
        "Content-Length: 13\r\n"
        "\r\n"
        "Hello, Cymra!";

    CHECK(bytesWritten == strlen(expected));
    CHECK(memcmp(buffer, expected, bytesWritten) == 0);

    return true;
}

static bool test_serialize_response_with_header() {
    CyHttpResponse response;
    cyHttpResponseInit(&response);

    CHECK(cyHttpResponseAddHeader(
        &response,
        (CyString) { "Content-Type", 12 },
        (CyString) { "text/plain", 10 }
    ));

    char buffer[BUFFER_SIZE];
    size_t bytesWritten = 0;

    CHECK(cyHttpSerializeResponse(
        &response, CY_HTTP_METHOD_GET,
        buffer, sizeof(buffer), &bytesWritten
    ) == CY_HTTP_SERIALIZE_SUCCESS);

    const char* expected =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/plain\r\n"
        "Content-Length: 0\r\n"
        "\r\n";

    CHECK(bytesWritten == strlen(expected));
    CHECK(memcmp(buffer, expected, bytesWritten) == 0);

    return true;
}

static bool test_serialize_binary_body() {
    CyHttpResponse response;
    cyHttpResponseInit(&response);

    const char body[] = { 'A', '\0', 'B', 'C' };

    CHECK(cyHttpResponseSetBody(
        &response,
        (CyString) { body, sizeof(body) }
    ));

    char buffer[BUFFER_SIZE];
    size_t bytesWritten = 0;

    CHECK(cyHttpSerializeResponse(
        &response, CY_HTTP_METHOD_GET,
        buffer, sizeof(buffer), &bytesWritten
    ) == CY_HTTP_SERIALIZE_SUCCESS);

    const char* headerEnd = "\r\n\r\n";
    char* bodyStart = strstr(buffer, headerEnd);

    CHECK(bodyStart != nullptr);

    bodyStart += 4;

    CHECK((size_t)(buffer + bytesWritten - bodyStart) == sizeof(body));
    CHECK(memcmp(bodyStart, body, sizeof(body)) == 0);

    return true;
}

static bool test_serialize_head_response() {
    CyHttpResponse response;
    cyHttpResponseInit(&response);

    CHECK(cyHttpResponseSetBody(
        &response,
        (CyString) { "Hello", 5 }
    ));

    char buffer[BUFFER_SIZE];
    size_t bytesWritten = 0;

    CHECK(cyHttpSerializeResponse(
        &response, CY_HTTP_METHOD_HEAD,
        buffer, sizeof(buffer), &bytesWritten
    ) == CY_HTTP_SERIALIZE_SUCCESS);

    const char* expected =
        "HTTP/1.1 200 OK\r\n"
        "Content-Length: 5\r\n"
        "\r\n";

    CHECK(bytesWritten == strlen(expected));
    CHECK(memcmp(buffer, expected, bytesWritten) == 0);

    return true;
}

static bool test_serialize_204_response() {
    CyHttpResponse response;
    cyHttpResponseInit(&response);

    CHECK(cyHttpResponseSetStatus(&response, 204));

    char buffer[BUFFER_SIZE];
    size_t bytesWritten = 0;

    CHECK(cyHttpSerializeResponse(
        &response, CY_HTTP_METHOD_GET,
        buffer, sizeof(buffer), &bytesWritten
    ) == CY_HTTP_SERIALIZE_SUCCESS);

    const char* expected =
        "HTTP/1.1 204 No Content\r\n"
        "\r\n";

    CHECK(bytesWritten == strlen(expected));
    CHECK(memcmp(buffer, expected, bytesWritten) == 0);

    return true;
}

static bool test_serialize_205_response() {
    CyHttpResponse response;
    cyHttpResponseInit(&response);

    CHECK(cyHttpResponseSetStatus(&response, 205));

    char buffer[BUFFER_SIZE];
    size_t bytesWritten = 0;

    CHECK(cyHttpSerializeResponse(
        &response, CY_HTTP_METHOD_GET,
        buffer, sizeof(buffer), &bytesWritten
    ) == CY_HTTP_SERIALIZE_SUCCESS);

    const char* expected =
        "HTTP/1.1 205 Reset Content\r\n"
        "Content-Length: 0\r\n"
        "\r\n";

    CHECK(bytesWritten == strlen(expected));
    CHECK(memcmp(buffer, expected, bytesWritten) == 0);

    return true;
}

static bool test_serialize_304_response() {
    CyHttpResponse response;
    cyHttpResponseInit(&response);

    CHECK(cyHttpResponseSetStatus(&response, 304));

    char buffer[BUFFER_SIZE];
    size_t bytesWritten = 0;

    CHECK(cyHttpSerializeResponse(
        &response, CY_HTTP_METHOD_GET,
        buffer, sizeof(buffer), &bytesWritten
    ) == CY_HTTP_SERIALIZE_SUCCESS);

    const char* expected =
        "HTTP/1.1 304 Not Modified\r\n"
        "Content-Length: 0\r\n"
        "\r\n";

    CHECK(bytesWritten == strlen(expected));
    CHECK(memcmp(buffer, expected, bytesWritten) == 0);

    return true;
}

static bool test_serialize_204_with_body_rejected() {
    CyHttpResponse response;
    cyHttpResponseInit(&response);

    CHECK(cyHttpResponseSetStatus(&response, 204));
    CHECK(cyHttpResponseSetBody(
        &response,
        (CyString) { "Hello", 5 }
    ));

    char buffer[BUFFER_SIZE];
    size_t bytesWritten = 0;

    CHECK(cyHttpSerializeResponse(
        &response, CY_HTTP_METHOD_GET,
        buffer, sizeof(buffer), &bytesWritten
    ) == CY_HTTP_SERIALIZE_ERROR_INVALID_RESPONSE);

    CHECK(bytesWritten == 0);

    return true;
}

static bool test_serialize_content_length_header_rejected() {
    CyHttpResponse response;
    cyHttpResponseInit(&response);

    CHECK(cyHttpResponseAddHeader(
        &response,
        (CyString) { "Content-Length", 14 },
        (CyString) { "10", 2 }
    ));

    char buffer[BUFFER_SIZE];
    size_t bytesWritten = 0;

    CHECK(cyHttpSerializeResponse(
        &response, CY_HTTP_METHOD_GET,
        buffer, sizeof(buffer), &bytesWritten
    ) == CY_HTTP_SERIALIZE_ERROR_INVALID_RESPONSE);

    return true;
}

static bool test_serialize_buffer_too_small() {
    CyHttpResponse response;
    cyHttpResponseInit(&response);

    char buffer[8];
    size_t bytesWritten = 0;

    CHECK(cyHttpSerializeResponse(
        &response, CY_HTTP_METHOD_GET,
        buffer, sizeof(buffer), &bytesWritten
    ) == CY_HTTP_SERIALIZE_ERROR_BUFFER_TOO_SMALL);

    CHECK(bytesWritten == 0);

    return true;
}

static bool test_serialize_invalid_status() {
    CyHttpResponse response;
    cyHttpResponseInit(&response);

    response.statusCode = 99;

    char buffer[BUFFER_SIZE];
    size_t bytesWritten = 0;

    CHECK(cyHttpSerializeResponse(
        &response, CY_HTTP_METHOD_GET,
        buffer, sizeof(buffer), &bytesWritten
    ) == CY_HTTP_SERIALIZE_ERROR_INVALID_RESPONSE);

    return true;
}

int main() {
    TEST(serialize_simple_response);
    TEST(serialize_response_with_body);
    TEST(serialize_response_with_header);
    TEST(serialize_binary_body);
    TEST(serialize_head_response);
    TEST(serialize_204_response);
    TEST(serialize_205_response);
    TEST(serialize_304_response);
    TEST(serialize_204_with_body_rejected);
    TEST(serialize_content_length_header_rejected);
    TEST(serialize_buffer_too_small);
    TEST(serialize_invalid_status);

    printTestResults();

    return testsFailed == 0 ? 0 : 1;
}