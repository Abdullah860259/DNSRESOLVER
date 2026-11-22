#include "dns/api.hpp"

#include <winsock2.h>
#include <ws2tcpip.h>

#include <iostream>

bool queryDnsServer(const std::string &serverAddress,
                    const std::vector<uint8_t> &request,
                    std::vector<uint8_t> &response,
                    uint16_t port)
{
    // WSAStartup must be called before any Winsock socket operation.
    WSADATA wsaData{};
    const int startupResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (startupResult != 0)
    {
        std::cerr << "Socket initialization failed with error: " << startupResult << '\n';
        return false;
    }

    // DNS queries are sent over UDP to port 53.
    SOCKET socketHandle = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (socketHandle == INVALID_SOCKET)
    {
        std::cerr << "Socket creation failed with error: " << WSAGetLastError() << '\n';
        WSACleanup();
        return false;
    }

    // Bind to fixed local port 55555 so Wireshark can filter with: udp.port == 55555
    sockaddr_in localAddr{};
    localAddr.sin_family = AF_INET;
    localAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    localAddr.sin_port = htons(55555);

    if (bind(socketHandle, reinterpret_cast<const sockaddr *>(&localAddr), sizeof(localAddr)) == SOCKET_ERROR)
    {
        std::cerr << "Socket bind failed with error: " << WSAGetLastError() << '\n';
        closesocket(socketHandle);
        WSACleanup();
        return false;
    }

    sockaddr_in destination{};
    destination.sin_family = AF_INET;
    destination.sin_port = htons(port);

    if (inet_pton(AF_INET, serverAddress.c_str(), &destination.sin_addr) != 1)
    {
        std::cerr << "Invalid DNS server address: " << serverAddress << '\n';
        closesocket(socketHandle);
        WSACleanup();
        return false;
    }

    // Prevent a recursive lookup from waiting forever on an unreachable server.
    DWORD timeoutMilliseconds = 5000;
    if (setsockopt(socketHandle, SOL_SOCKET, SO_RCVTIMEO,
                   reinterpret_cast<const char *>(&timeoutMilliseconds),
                   sizeof(timeoutMilliseconds)) == SOCKET_ERROR)
    {
        std::cerr << "Failed to set socket timeout: " << WSAGetLastError() << '\n';
        closesocket(socketHandle);
        WSACleanup();
        return false;
    }

    const int bytesSent = sendto(
        socketHandle,
        reinterpret_cast<const char *>(request.data()),
        static_cast<int>(request.size()),
        0,
        reinterpret_cast<const sockaddr *>(&destination),
        sizeof(destination));

    if (bytesSent == SOCKET_ERROR || bytesSent != static_cast<int>(request.size()))
    {
        std::cerr << "DNS request failed to send with error: " << WSAGetLastError() << '\n';
        closesocket(socketHandle);
        WSACleanup();
        return false;
    }

    // A standard DNS-over-UDP response is limited to 512 bytes without EDNS.
    std::vector<uint8_t> receiveBuffer(512);
    sockaddr_in sender{};
    int senderLength = sizeof(sender);
    const int bytesReceived = recvfrom(
        socketHandle,
        reinterpret_cast<char *>(receiveBuffer.data()),
        static_cast<int>(receiveBuffer.size()),
        0,
        reinterpret_cast<sockaddr *>(&sender),
        &senderLength);

    if (bytesReceived == SOCKET_ERROR)
    {
        const int error = WSAGetLastError();
        if (error == WSAETIMEDOUT)
        {
            std::cerr << "DNS request timed out after 5 seconds\n";
        }
        else
        {
            std::cerr << "DNS response failed to arrive with error: " << error << '\n';
        }
        closesocket(socketHandle);
        WSACleanup();
        return false;
    }

    receiveBuffer.resize(static_cast<size_t>(bytesReceived));
    response = std::move(receiveBuffer);
    closesocket(socketHandle);
    WSACleanup();
    return true;
}
