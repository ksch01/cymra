cmake_minimum_required(VERSION 3.31)
project(cymra LANGUAGES C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)

# --------------------------------------------------
# Main executable
# --------------------------------------------------

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/src/*.c"
)

add_executable(cymra ${SOURCES})

target_include_directories(cymra PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)

if(WIN32)
    target_link_libraries(cymra PRIVATE ws2_32)
endif()

# --------------------------------------------------
# Build configuration
# --------------------------------------------------

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
add_compile_definitions(CYMRA_BUILD_DEBUG)

target_compile_options(cymra PRIVATE
    -g
    -O0
    -Wall
    -Wextra
)

elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
target_compile_options(cymra PRIVATE
    -O3
    -march=native
    -DNDEBUG
)

else()
target_compile_options(cymra PRIVATE
    -O2
    -Wall
    -Wextra
    -Werror
    -march=native
)
endif()

# --------------------------------------------------
# Tests
# --------------------------------------------------

include(CTest)

if(BUILD_TESTING)

add_executable(cymra_http_parser_tests
tests/http/test_http_parser.c
src/http/cy_http_parser.c
)

target_include_directories(
cymra_http_parser_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/tests
)

add_executable(cymra_http_response_tests
        tests/http/test_http_response.c
        src/http/cy_http_response.c
)

target_include_directories(
        cymra_http_response_tests PRIVATE
        ${CMAKE_SOURCE_DIR}/src
        ${CMAKE_SOURCE_DIR}/include
        ${CMAKE_SOURCE_DIR}/tests
)

if(WIN32)
target_link_libraries(cymra_http_parser_tests PRIVATE ws2_32)
endif()

target_compile_options(cymra_http_parser_tests PRIVATE
    -Wall
    -Wextra
)

add_test(
    NAME http_parser
    COMMAND cymra_http_parser_tests
)

endif()