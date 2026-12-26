/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#include "http/cy_http_parser.h"

#include <stdio.h>
#include <string.h>

#define TEST_BUFFER_SIZE CY_HTTP_BUFFER_SIZE

static int testsRun = 0;
static int testsFailed = 0;

#define CHECK(condition)                                      \
    do {                                                      \
        if (!(condition)) {                                   \
            printf("    FAILED: %s (line %d)\n",              \
                   #condition, __LINE__);                     \
            return false;                                     \
        }                                                     \
    } while (0)

#define TEST(name)                                            \
    do {                                                      \
        ++testsRun;                                           \
        printf("[TEST] %s\n", #name);                         \
        if (test_##name())                                    \
            printf("    PASSED\n");                           \
        else                                                  \
            ++testsFailed;                                    \
    } while (0)

static CyHttpParseResult parse(
    CyHttpParser* parser,
    char* buffer,
    size_t received
) {
    return cyHttpParserParse(
        parser,
        buffer,
        TEST_BUFFER_SIZE,
        received
    );
}

/* A complete, valid HTTP/1.1 request. */
static bool test_simple_get()
{
    char buffer[TEST_BUFFER_SIZE] =
        "GET /hello HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "\r\n";

    const size_t received = strlen(buffer);

    CyHttpParser parser;
    cyHttpParserInit(&parser);

    CHECK(parse(&parser, buffer, received) == CY_HTTP_PARSE_COMPLETE);

    CHECK(parser.request.path.length == 6);
    CHECK(memcmp(parser.request.path.data, "/hello", 6) == 0);

    CHECK(parser.request.headerCount == 1);
    CHECK(parser.request.body.length == 0);

    return true;
}

/* The query string must be separated from the path. */
static bool test_query_string()
{
    char buffer[TEST_BUFFER_SIZE] =
        "GET /users?id=42&active=true HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "\r\n";

    CyHttpParser parser;
    cyHttpParserInit(&parser);

    CHECK(parse(&parser, buffer, strlen(buffer)) == CY_HTTP_PARSE_COMPLETE);

    CHECK(parser.request.path.length == 6);
    CHECK(memcmp(parser.request.path.data, "/users", 6) == 0);

    CHECK(parser.request.query.length == 17);
    CHECK(memcmp(
        parser.request.query.data,
        "id=42&active=true",
        17
    ) == 0);

    return true;
}

/* A request can arrive in multiple TCP reads. */
static bool test_fragmented_request()
{
    char buffer[TEST_BUFFER_SIZE] = {0};

    const char* part1 = "GET /hello HTTP/1.1\r\nHost:";
    const char* part2 = " localhost\r\n\r\n";

    CyHttpParser parser;
    cyHttpParserInit(&parser);

    const size_t len1 = strlen(part1);
    memcpy(buffer, part1, len1);

    CHECK(parse(&parser, buffer, len1) == CY_HTTP_PARSE_INCOMPLETE);

    const size_t len2 = strlen(part2);
    memcpy(buffer + len1, part2, len2);

    CHECK(parse(
        &parser,
        buffer,
        len1 + len2
    ) == CY_HTTP_PARSE_COMPLETE);

    CHECK(parser.request.path.length == 6);
    CHECK(parser.request.headerCount == 1);

    return true;
}

/* The body can also arrive in multiple reads. */
static bool test_fragmented_body()
{
    char buffer[TEST_BUFFER_SIZE] = {0};

    const char* part1 =
        "POST /data HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "Content-Length: 5\r\n"
        "\r\n"
        "he";

    const char* part2 = "llo";

    CyHttpParser parser;
    cyHttpParserInit(&parser);

    const size_t len1 = strlen(part1);
    memcpy(buffer, part1, len1);

    CHECK(parse(&parser, buffer, len1) == CY_HTTP_PARSE_INCOMPLETE);

    const size_t len2 = strlen(part2);
    memcpy(buffer + len1, part2, len2);

    CHECK(parse(
        &parser,
        buffer,
        len1 + len2
    ) == CY_HTTP_PARSE_COMPLETE);

    CHECK(parser.request.body.length == 5);
    CHECK(memcmp(parser.request.body.data, "hello", 5) == 0);

    return true;
}

/* HTTP/1.1 requires exactly one Host header. */
static bool test_missing_host()
{
    char buffer[TEST_BUFFER_SIZE] =
        "GET / HTTP/1.1\r\n"
        "\r\n";

    CyHttpParser parser;
    cyHttpParserInit(&parser);

    CHECK(parse(&parser, buffer, strlen(buffer)) == CY_HTTP_PARSE_ERROR);
    CHECK(parser.error == CY_HTTP_PARSE_ERROR_BAD_REQUEST);

    return true;
}

/* Duplicate Host headers must be rejected. */
static bool test_duplicate_host()
{
    char buffer[TEST_BUFFER_SIZE] =
        "GET / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "Host: example.com\r\n"
        "\r\n";

    CyHttpParser parser;
    cyHttpParserInit(&parser);

    CHECK(parse(&parser, buffer, strlen(buffer)) == CY_HTTP_PARSE_ERROR);
    CHECK(parser.error == CY_HTTP_PARSE_ERROR_BAD_REQUEST);

    return true;
}

/* Duplicate Content-Length headers must be rejected. */
static bool test_duplicate_content_length()
{
    char buffer[TEST_BUFFER_SIZE] =
        "POST / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "Content-Length: 5\r\n"
        "Content-Length: 5\r\n"
        "\r\n"
        "hello";

    CyHttpParser parser;
    cyHttpParserInit(&parser);

    CHECK(parse(&parser, buffer, strlen(buffer)) == CY_HTTP_PARSE_ERROR);
    CHECK(parser.error == CY_HTTP_PARSE_ERROR_BAD_REQUEST);

    return true;
}

/* Content-Length must contain decimal digits only. */
static bool test_invalid_content_length()
{
    char buffer[TEST_BUFFER_SIZE] =
        "POST / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "Content-Length: abc\r\n"
        "\r\n";

    CyHttpParser parser;
    cyHttpParserInit(&parser);

    CHECK(parse(&parser, buffer, strlen(buffer)) == CY_HTTP_PARSE_ERROR);
    CHECK(parser.error == CY_HTTP_PARSE_ERROR_BAD_REQUEST);

    return true;
}

/* Transfer-Encoding is currently unsupported. */
static bool test_unsupported_transfer_encoding()
{
    char buffer[TEST_BUFFER_SIZE] =
        "POST / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "Transfer-Encoding: chunked\r\n"
        "\r\n";

    CyHttpParser parser;
    cyHttpParserInit(&parser);

    CHECK(parse(&parser, buffer, strlen(buffer)) == CY_HTTP_PARSE_ERROR);

    CHECK(
        parser.error ==
        CY_HTTP_PARSE_ERROR_UNSUPPORTED_TRANSFER_ENCODING
    );

    return true;
}

/* Content-Length and Transfer-Encoding together are rejected. */
static bool test_transfer_encoding_with_content_length()
{
    char buffer[TEST_BUFFER_SIZE] =
        "POST / HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "Content-Length: 5\r\n"
        "Transfer-Encoding: chunked\r\n"
        "\r\n";

    CyHttpParser parser;
    cyHttpParserInit(&parser);

    CHECK(parse(&parser, buffer, strlen(buffer)) == CY_HTTP_PARSE_ERROR);
    CHECK(parser.error == CY_HTTP_PARSE_ERROR_BAD_REQUEST);

    return true;
}

/* Invalid line endings must be rejected. */
static bool test_invalid_line_ending()
{
    char buffer[TEST_BUFFER_SIZE] =
        "GET / HTTP/1.1\n"
        "Host: localhost\r\n"
        "\r\n";

    CyHttpParser parser;
    cyHttpParserInit(&parser);

    CHECK(parse(&parser, buffer, strlen(buffer)) == CY_HTTP_PARSE_ERROR);
    CHECK(parser.error == CY_HTTP_PARSE_ERROR_BAD_REQUEST);

    return true;
}

static bool test_http_methods()
{
    const struct {
        const char* name;
        CyHttpRequestMethod expected;
    } cases[] = {
        { .name = "GET",     .expected = CY_HTTP_METHOD_GET },
        { .name = "HEAD",    .expected = CY_HTTP_METHOD_HEAD },
        { .name = "POST",    .expected = CY_HTTP_METHOD_POST },
        { .name = "PUT",     .expected = CY_HTTP_METHOD_PUT },
        { .name = "DELETE",  .expected = CY_HTTP_METHOD_DELETE },
        { .name = "CONNECT", .expected = CY_HTTP_METHOD_CONNECT },
        { .name = "OPTIONS", .expected = CY_HTTP_METHOD_OPTIONS },
        { .name = "TRACE",   .expected = CY_HTTP_METHOD_TRACE },
        { .name = "PATCH",   .expected = CY_HTTP_METHOD_PATCH },
        { .name = "UNKNOWN", .expected = CY_HTTP_METHOD_UNKNOWN },
        { .name = "SOMETHING", .expected = CY_HTTP_METHOD_UNKNOWN },
        { .name = "get", .expected = CY_HTTP_METHOD_UNKNOWN },
    };

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        char buffer[TEST_BUFFER_SIZE];

        const int length = snprintf(
            buffer,
            sizeof(buffer),
            "%s / HTTP/1.1\r\n"
            "Host: localhost\r\n"
            "\r\n",
            cases[i].name
        );

        CHECK(length > 0);
        CHECK((size_t)length < sizeof(buffer));

        CyHttpParser parser;
        cyHttpParserInit(&parser);

        CHECK(
            parse(&parser, buffer, (size_t)length)
            == CY_HTTP_PARSE_COMPLETE
        );

        CHECK(parser.request.method == cases[i].expected);
    }

    return true;
}

int main()
{
    TEST(simple_get);
    TEST(query_string);
    TEST(fragmented_request);
    TEST(fragmented_body);
    TEST(missing_host);
    TEST(duplicate_host);
    TEST(duplicate_content_length);
    TEST(invalid_content_length);
    TEST(unsupported_transfer_encoding);
    TEST(transfer_encoding_with_content_length);
    TEST(invalid_line_ending);
    TEST(http_methods);

    printf("\nTests: %d, Failed: %d\n", testsRun, testsFailed);

    return testsFailed == 0 ? 0 : 1;
}