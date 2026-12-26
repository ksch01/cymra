cmake_minimum_required(VERSION 3.31)
project(cymra LANGUAGES C)

set(CMAKE_C_STANDARD 23)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.c")

add_executable(cymra ${SOURCES})

target_include_directories(cymra PRIVATE ${CMAKE_SOURCE_DIR}/src PUBLIC ${CMAKE_SOURCE_DIR}/include)

if(WIN32)
    target_link_libraries(cymra PRIVATE ws2_32)
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_definitions(CYMRA_BUILD_DEBUG)
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_options(cymra PRIVATE
            -g
            -O0
            -Wall
            -Wextra
    )
elseif (CMAKE_BUILD_TYPE STREQUAL "Release")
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