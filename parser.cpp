#include "parser.hpp"

#include "dns_types.hpp"

#include <winsock2.h>
#include <ws2tcpip.h>

#include <iostream>

namespace
{
bool skipDnsName(const std::vector<uint8_t> &buffer, size_t &offset)
{
    while (offset < buffer.size())
    {
        const uint8_t length = buffer[offset];
        if (length == 0)
        {
            ++offset;
            return true;
        }
        if ((length & 0xC0) == 0xC0)
        {
            // A compressed name is represented by a two-byte pointer.
            if (offset + 2 > buffer.size())
            {
                return false;
            }
            offset += 2;
            return true;
        }
        if ((length & 0xC0) != 0 || offset + 1 + length > buffer.size())
        {
            return false;
        }
        offset += 1 + length;
    }
    return false;
}
}

bool parseDnsResponse(const std::vector<uint8_t> &response,
                      uint16_t expectedQueryId,
                      std::vector<DnsAnswer> &answers)
{
    answers.clear();
    if (response.size() < sizeof(DNSHeader))
    {
        std::cerr << "DNS response is shorter than its header\n";
        return false;
    }

    // Validate the transaction ID before interpreting any answer records.
    const auto *header = reinterpret_cast<const DNSHeader *>(response.data());
    if (ntohs(header->id) != expectedQueryId)
    {
        std::cerr << "DNS response has an unexpected query ID\n";
        return false;
    }

    const uint16_t flags = ntohs(header->flags);
    if ((flags & 0x000F) != 0)
    {
        std::cerr << "DNS server returned error code: " << (flags & 0x000F) << '\n';
        return false;
    }

    // The answer section follows the question name, type, and class.
    size_t offset = sizeof(DNSHeader);
    if (!skipDnsName(response, offset) || offset + sizeof(DNSQFooter) > response.size())
    {
        std::cerr << "DNS response contains an invalid question\n";
        return false;
    }
    offset += sizeof(DNSQFooter);

    const uint16_t answerCount = ntohs(header->ancount);
    for (uint16_t i = 0; i < answerCount; ++i)
    {
        if (!skipDnsName(response, offset) ||
            offset + sizeof(DNSAnswerHeader) > response.size())
        {
            std::cerr << "DNS response contains an invalid answer\n";
            return false;
        }

        const auto *answer = reinterpret_cast<const DNSAnswerHeader *>(response.data() + offset);
        offset += sizeof(DNSAnswerHeader);
        const uint16_t type = ntohs(answer->type);
        const uint16_t dataLength = ntohs(answer->rdlength);
        if (offset + dataLength > response.size())
        {
            std::cerr << "DNS response contains truncated answer data\n";
            return false;
        }

        // Only A records contain four raw bytes that can be formatted as IPv4.
        if (type == 1 && dataLength == 4)
        {
            char address[INET_ADDRSTRLEN]{};
            if (inet_ntop(AF_INET, response.data() + offset, address, sizeof(address)) != nullptr)
            {
                answers.push_back({address, ntohl(answer->ttl)});
            }
        }
        offset += dataLength;
    }
    return true;
}
