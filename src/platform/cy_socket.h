/*
 * MIT License
 * Copyright (c) 2026 Kevin Schmidt
 * SPDX-License-Identifier: MIT
 */

#pragma once

typedef enum CySocketError {
    CY_SOCKET_ERROR_WOULDBLOCK,
    CY_SOCKET_ERROR_INTR,
    CY_SOCKET_ERROR_BADF,
    CY_SOCKET_ERROR_ACCES,
    CY_SOCKET_ERROR_FAULT,
    CY_SOCKET_ERROR_INVAL,
    CY_SOCKET_ERROR_MFILE,
    CY_SOCKET_ERROR_NFILE,
    CY_SOCKET_ERROR_INPROGRESS,
    CY_SOCKET_ERROR_ALREADY,
    CY_SOCKET_ERROR_NOTSOCK,
    CY_SOCKET_ERROR_DESTADDRREQ,
    CY_SOCKET_ERROR_MSGSIZE,
    CY_SOCKET_ERROR_PROTOTYPE,
    CY_SOCKET_ERROR_NOPROTOOPT,
    CY_SOCKET_ERROR_PROTONOSUPPORT,
    CY_SOCKET_ERROR_AFNOSUPPORT,
    CY_SOCKET_ERROR_ADDRINUSE,
    CY_SOCKET_ERROR_ADDRNOTAVAIL,
    CY_SOCKET_ERROR_NETDOWN,
    CY_SOCKET_ERROR_NETUNREACH,
    CY_SOCKET_ERROR_NETRESET,
    CY_SOCKET_ERROR_CONNABORTED,
    CY_SOCKET_ERROR_NOBUFS,
    CY_SOCKET_ERROR_ISCONN,
    CY_SOCKET_ERROR_NOTCONN,
    CY_SOCKET_ERROR_TIMEDOUT,
    CY_SOCKET_ERROR_CONNREFUSED,
    CY_SOCKET_ERROR_HOSTUNREACH,
    CY_SOCKET_ERROR_NOMEM,
    CY_SOCKET_ERROR_OPNOTSUPP,
    CY_SOCKET_ERROR_BROKENPIPE,
    CY_SOCKET_ERROR_CONNRESET,
    CY_SOCKET_ERROR_SHUTDOWN,
    CY_SOCKET_ERROR_HOSTDOWN,
    CY_SOCKET_ERROR_NOTINITIALISED,
    CY_SOCKET_ERROR_UNKNOWN,
} CySocketError;

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
    #endif

    #include <winsock2.h>
    #include <ws2tcpip.h>

    typedef SOCKET CySocket;

    constexpr CySocket INVALID_SOCK = INVALID_SOCKET;

    extern WSADATA cySocketWsa;

    static int cySocketInit() {
        return WSAStartup(MAKEWORD(2, 2), &cySocketWsa);
    }

    static int cySocketCleanup() {
        return WSACleanup();
    }

    static void cySocketClose(const CySocket s) {
        if (s != INVALID_SOCK) closesocket(s);
    }

static CySocketError cySocketGetError() {
    switch (WSAGetLastError()) {
        case WSAEINTR: return CY_SOCKET_ERROR_INTR;
        case WSAEBADF: return CY_SOCKET_ERROR_BADF;
        case WSAEACCES: return CY_SOCKET_ERROR_ACCES;
        case WSAEFAULT: return CY_SOCKET_ERROR_FAULT;
        case WSAEINVAL: return CY_SOCKET_ERROR_INVAL;
        case WSAEMFILE: return CY_SOCKET_ERROR_MFILE;
        case WSAEWOULDBLOCK: return CY_SOCKET_ERROR_WOULDBLOCK;
        case WSAEINPROGRESS: return CY_SOCKET_ERROR_INPROGRESS;
        case WSAEALREADY: return CY_SOCKET_ERROR_ALREADY;
        case WSAENOTSOCK: return CY_SOCKET_ERROR_NOTSOCK;
        case WSAEDESTADDRREQ: return CY_SOCKET_ERROR_DESTADDRREQ;
        case WSAEMSGSIZE: return CY_SOCKET_ERROR_MSGSIZE;
        case WSAEPROTOTYPE: return CY_SOCKET_ERROR_PROTOTYPE;
        case WSAENOPROTOOPT: return CY_SOCKET_ERROR_NOPROTOOPT;
        case WSAEPROTONOSUPPORT: return CY_SOCKET_ERROR_PROTONOSUPPORT;
        case WSAEAFNOSUPPORT: return CY_SOCKET_ERROR_AFNOSUPPORT;
        case WSAEADDRINUSE: return CY_SOCKET_ERROR_ADDRINUSE;
        case WSAEADDRNOTAVAIL: return CY_SOCKET_ERROR_ADDRNOTAVAIL;
        case WSAENETDOWN: return CY_SOCKET_ERROR_NETDOWN;
        case WSAENETUNREACH: return CY_SOCKET_ERROR_NETUNREACH;
        case WSAENETRESET: return CY_SOCKET_ERROR_NETRESET;
        case WSAECONNABORTED: return CY_SOCKET_ERROR_CONNABORTED;
        case WSAECONNRESET: return CY_SOCKET_ERROR_CONNRESET;
        case WSAENOBUFS: return CY_SOCKET_ERROR_NOBUFS;
        case WSAEISCONN: return CY_SOCKET_ERROR_ISCONN;
        case WSAENOTCONN: return CY_SOCKET_ERROR_NOTCONN;
        case WSAESHUTDOWN: return CY_SOCKET_ERROR_SHUTDOWN;
        case WSAETIMEDOUT: return CY_SOCKET_ERROR_TIMEDOUT;
        case WSAECONNREFUSED: return CY_SOCKET_ERROR_CONNREFUSED;
        case WSAEHOSTDOWN: return CY_SOCKET_ERROR_HOSTDOWN;
        case WSAEHOSTUNREACH: return CY_SOCKET_ERROR_HOSTUNREACH;
        case WSA_NOT_ENOUGH_MEMORY: return CY_SOCKET_ERROR_NOMEM;
        case WSANOTINITIALISED: return CY_SOCKET_ERROR_NOTINITIALISED;
        case WSAEOPNOTSUPP: return CY_SOCKET_ERROR_OPNOTSUPP;
        default: return CY_SOCKET_ERROR_UNKNOWN;
    }
}

    static int cySocketSetNonBlocking(const CySocket s, const bool enabled) {
        u_long mode = enabled ? 1UL : 0UL;

        if (ioctlsocket(s, FIONBIO, &mode) == SOCKET_ERROR) {
            return -1;
        }

        return 0;
    }

#define CLOSE_SOCKET(s) closesocket(s)

#else

    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <fcntl.h>
    #include <unistd.h>
    #include <errno.h>
    #include <string.h>

    typedef int CySocket;

    constexpr CySocket INVALID_SOCK = -1;
    constexpr int SOCKET_ERROR = -1;

    static int cySocketInit() {
        return 0;
    }

    static int cySocketCleanup() {
        return 0;
    }

    static void cySocketClose(const CySocket s) {
        if (s != INVALID_SOCK) close(s);
    }

    static inline CySocketError cySocketGetError() {
        int error = errno;

        if (error == EAGAIN || error == EWOULDBLOCK) return CY_SOCKET_ERROR_WOULDBLOCK;

        switch (error) {
            case EINTR: return CY_SOCKET_ERROR_INTR;
            case EBADF: return CY_SOCKET_ERROR_BADF;
            case EACCES: return CY_SOCKET_ERROR_ACCES;
            case EFAULT: return CY_SOCKET_ERROR_FAULT;
            case EINVAL: return CY_SOCKET_ERROR_INVAL;
            case EMFILE: return CY_SOCKET_ERROR_MFILE;
            case ENFILE: return CY_SOCKET_ERROR_NFILE;
            case EINPROGRESS: return CY_SOCKET_ERROR_INPROGRESS;
            case EALREADY: return CY_SOCKET_ERROR_ALREADY;
            case ENOTSOCK: return CY_SOCKET_ERROR_NOTSOCK;
            case EDESTADDRREQ: return CY_SOCKET_ERROR_DESTADDRREQ;
            case EMSGSIZE: return CY_SOCKET_ERROR_MSGSIZE;
            case EPROTOTYPE: return CY_SOCKET_ERROR_PROTOTYPE;
            case ENOPROTOOPT: return CY_SOCKET_ERROR_NOPROTOOPT;
            case EPROTONOSUPPORT: return CY_SOCKET_ERROR_PROTONOSUPPORT;
            case EAFNOSUPPORT: return CY_SOCKET_ERROR_AFNOSUPPORT;
            case EADDRINUSE: return CY_SOCKET_ERROR_ADDRINUSE;
            case EADDRNOTAVAIL: return CY_SOCKET_ERROR_ADDRNOTAVAIL;
            case ENETDOWN: return CY_SOCKET_ERROR_NETDOWN;
            case ENETUNREACH: return CY_SOCKET_ERROR_NETUNREACH;
            case ENETRESET: return CY_SOCKET_ERROR_NETRESET;
            case ECONNABORTED: return CY_SOCKET_ERROR_CONNABORTED;
            case ENOBUFS: return CY_SOCKET_ERROR_NOBUFS;
            case EISCONN: return CY_SOCKET_ERROR_ISCONN;
            case ENOTCONN: return CY_SOCKET_ERROR_NOTCONN;
            case ETIMEDOUT: return CY_SOCKET_ERROR_TIMEDOUT;
            case ECONNREFUSED: return CY_SOCKET_ERROR_CONNREFUSED;
            case EHOSTUNREACH: return CY_SOCKET_ERROR_HOSTUNREACH;
            case ENOMEM: return CY_SOCKET_ERROR_NOMEM;
            case EOPNOTSUPP: return CY_SOCKET_ERROR_OPNOTSUPP;
            case EPIPE: return CY_SOCKET_ERROR_BROKENPIPE;
            default: return CY_SOCKET_ERROR_UNKNOWN;
        }
    }

    static inline int cySocketSetNonBlocking(CySocket s, bool enabled) {
        int flags = fcntl(s, F_GETFL, 0);

        if (flags == -1) {
            return -1;
        }

        if (enabled) {
            flags |= O_NONBLOCK;
        } else {
            flags &= ~O_NONBLOCK;
        }

        if (fcntl(s, F_SETFL, flags) == -1) {
            return -1;
        }

        return 0;
    }

#endif
