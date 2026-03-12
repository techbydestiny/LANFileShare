#pragma once
#include <string>

// OS Detection
#ifdef _WIN32
    #define OS_WINDOWS 1
#elif __APPLE__
    #define OS_MAC 1
#elif __linux__
    #define OS_LINUX 1
#endif

// Socket includes and initialization
#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <ifaddrs.h>
    #include <netdb.h>
#endif

// Socket types (make them work on both)
#ifdef _WIN32
    typedef SOCKET SocketHandle;
    const SocketHandle INVALID_SOCKET_HANDLE = INVALID_SOCKET;
    #define CLOSE_SOCKET(s) closesocket(s)
#else
    typedef int SocketHandle;
    const SocketHandle INVALID_SOCKET_HANDLE = -1;
    #define CLOSE_SOCKET(s) close(s)
#endif

// Platform initialization/cleanup
inline bool initSockets() {
    #ifdef _WIN32
        WSADATA wsaData;
        return WSAStartup(MAKEWORD(2, 2), &wsaData) == 0;
    #else
        return true; // Unix doesn't need init
    #endif
}

inline void cleanupSockets() {
    #ifdef _WIN32
        WSACleanup();
    #endif
}

// Cross-platform sleep
inline void sleepMs(int milliseconds) {
    #ifdef _WIN32
        Sleep(milliseconds);
    #else
        usleep(milliseconds * 1000);
    #endif
}

// Get hostname (works on all platforms)
inline std::string getHostname() {
    char hostname[256];
    #ifdef _WIN32
        DWORD size = sizeof(hostname);
        if (GetComputerNameA(hostname, &size)) {
            return std::string(hostname);
        }
    #else
        if (gethostname(hostname, sizeof(hostname)) == 0) {
            return std::string(hostname);
        }
    #endif
    return "Unknown";
}