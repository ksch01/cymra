/*
 * Cymra Engine
 * Copyright (c) 2026
 */

#pragma once

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
    #endif

    #include <winsock2.h>
    #include <ws2tcpip.h>

    typedef SOCKET CySocket;

    constexpr CySocket INVALID_SOCK = INVALID_SOCKET;

    WSADATA wsa;
    static int cySocketInit() {
        return WSAStartup(MAKEWORD(2, 2), &wsa);
    }

    static int cySocketCleanup() {
        return WSACleanup();
    }

    static void cySocketClose(const CySocket s) {
        closesocket(s);
    }

#define CLOSE_SOCKET(s) closesocket(s)

#else

    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>

    typedef int CySocket;

    constexpr CySocket INVALID_SOCK = -1;

    static int cySocketInit() {
        return 0;
    }

    static int cySocketCleanup() {

    }

    static void cySocketClose(const CySocket s) {
        close(s);
    }

#endif
