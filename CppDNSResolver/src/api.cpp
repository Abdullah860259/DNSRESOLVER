#include "dns/api.hpp"

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    using SocketHandle = SOCKET;
    using SockLen = int;
    constexpr SocketHandle kInvalidSocket = INVALID_SOCKET;
    constexpr int kSocketError = SOCKET_ERROR;
    #define CLOSE_SOCKET closesocket
    #define GET_LAST_ERROR() WSAGetLastError()
#else
    #include <arpa/inet.h>
    #include <cerrno>
    #include <cstring>
    #include <netinet/in.h>
    #include <sys/socket.h>
    #include <sys/time.h>
    #include <unistd.h>
    using SocketHandle = int;
    using SockLen = socklen_t;
    constexpr SocketHandle kInvalidSocket = -1;
    constexpr int kSocketError = -1;
    #define CLOSE_SOCKET close
    #define GET_LAST_ERROR() errno
#endif

#include <iostream>

namespace
{
// RAII helper to ensure Winsock is cleaned up on Windows and a no-op on Linux.
struct SocketRuntime
{
    bool ok = true;

    SocketRuntime()
    {
#ifdef _WIN32
        WSADATA wsaData{};
        const int startupResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
        if (startupResult != 0)
        {
            std::cerr << "Socket initialization failed with error: " << startupResult << '\n';
            ok = false;
        }
#endif
    }

    ~SocketRuntime()
    {
#ifdef _WIN32
        if (ok)
        {
            WSACleanup();
        }
#endif
    }
};
} // namespace

bool queryDnsServer(const std::string &serverAddress,
                    const std::vector<uint8_t> &request,
                    std::vector<uint8_t> &response,
                    uint16_t port)
{
    SocketRuntime runtime;
    if (!runtime.ok)
    {
        return false;
    }

    // DNS queries are sent over UDP to port 53.
    SocketHandle socketHandle = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (socketHandle == kInvalidSocket)
    {
        std::cerr << "Socket creation failed with error: " << GET_LAST_ERROR() << '\n';
        return false;
    }

    // Allow immediate reuse of local port 55555 across rapid sequential DNS queries.
    int reuseAddr = 1;
    setsockopt(socketHandle, SOL_SOCKET, SO_REUSEADDR,
               reinterpret_cast<const char *>(&reuseAddr), sizeof(reuseAddr));

    // Bind to fixed local port 55555 so Wireshark can filter with: udp.port == 55555
    sockaddr_in localAddr{};
    localAddr.sin_family = AF_INET;
    localAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    localAddr.sin_port = htons(55555);

    if (bind(socketHandle, reinterpret_cast<const sockaddr *>(&localAddr), sizeof(localAddr)) == kSocketError)
    {
        std::cerr << "Socket bind failed with error: " << GET_LAST_ERROR() << '\n';
        CLOSE_SOCKET(socketHandle);
        return false;
    }

    sockaddr_in destination{};
    destination.sin_family = AF_INET;
    destination.sin_port = htons(port);

    if (inet_pton(AF_INET, serverAddress.c_str(), &destination.sin_addr) != 1)
    {
        std::cerr << "Invalid DNS server address: " << serverAddress << '\n';
        CLOSE_SOCKET(socketHandle);
        return false;
    }

    // Prevent a recursive lookup from waiting forever on an unreachable server.
#ifdef _WIN32
    DWORD timeoutMilliseconds = 5000;
    const int timeoutResult = setsockopt(socketHandle, SOL_SOCKET, SO_RCVTIMEO,
                                         reinterpret_cast<const char *>(&timeoutMilliseconds),
                                         sizeof(timeoutMilliseconds));
#else
    timeval timeout{};
    timeout.tv_sec = 5;
    timeout.tv_usec = 0;
    const int timeoutResult = setsockopt(socketHandle, SOL_SOCKET, SO_RCVTIMEO,
                                         &timeout, sizeof(timeout));
#endif

    if (timeoutResult == kSocketError)
    {
        std::cerr << "Failed to set socket timeout: " << GET_LAST_ERROR() << '\n';
        CLOSE_SOCKET(socketHandle);
        return false;
    }

    const auto bytesSent = sendto(
        socketHandle,
        reinterpret_cast<const char *>(request.data()),
        static_cast<int>(request.size()),
        0,
        reinterpret_cast<const sockaddr *>(&destination),
        sizeof(destination));

    if (bytesSent == kSocketError || bytesSent != static_cast<decltype(bytesSent)>(request.size()))
    {
        std::cerr << "DNS request failed to send with error: " << GET_LAST_ERROR() << '\n';
        CLOSE_SOCKET(socketHandle);
        return false;
    }

    // A standard DNS-over-UDP response is limited to 512 bytes without EDNS.
    std::vector<uint8_t> receiveBuffer(512);
    sockaddr_in sender{};
    SockLen senderLength = sizeof(sender);
    const auto bytesReceived = recvfrom(
        socketHandle,
        reinterpret_cast<char *>(receiveBuffer.data()),
        static_cast<int>(receiveBuffer.size()),
        0,
        reinterpret_cast<sockaddr *>(&sender),
        &senderLength);

    if (bytesReceived == kSocketError)
    {
        const int error = GET_LAST_ERROR();
#ifdef _WIN32
        const bool isTimeout = (error == WSAETIMEDOUT);
#else
        const bool isTimeout = (error == EAGAIN || error == EWOULDBLOCK);
#endif
        if (isTimeout)
        {
            std::cerr << "DNS request timed out after 5 seconds\n";
        }
        else
        {
            std::cerr << "DNS response failed to arrive with error: " << error << '\n';
        }
        CLOSE_SOCKET(socketHandle);
        return false;
    }

    receiveBuffer.resize(static_cast<size_t>(bytesReceived));
    response = std::move(receiveBuffer);
    CLOSE_SOCKET(socketHandle);
    return true;
}