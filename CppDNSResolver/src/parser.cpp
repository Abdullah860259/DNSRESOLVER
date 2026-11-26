#include "dns/parser.hpp"
#include "dns/dns_types.hpp"

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
#else
    #include <arpa/inet.h>   // inet_pton(), inet_ntop(), htons(), ntohs(), htonl(), ntohl()
    #include <netdb.h>       // getaddrinfo(), freeaddrinfo(), gai_strerror()
    #include <netinet/in.h>  // sockaddr_in, sockaddr_in6, in_addr, IPPROTO_UDP, IPPROTO_TCP
#endif

#include <iostream>
#include <cstdint>

bool readDnsName(const std::vector<uint8_t> &packet, size_t &cursor, std::string &out_name)
{
    out_name.clear();

    size_t pos = cursor;
    bool jumped = false;
    size_t jumps = 0;
    const size_t max_jumps = packet.size() / 2 + 4;

    while (true)
    {
        if (pos >= packet.size())
        {
            return false; // Truncated packet
        }

        uint8_t b = packet[pos];

        // 0x00 terminates a label sequence
        if (b == 0)
        {
            if (!jumped)
            {
                cursor = pos + 1;
            }
            if (!out_name.empty() && out_name.back() == '.')
            {
                out_name.pop_back();
            }
            return true;
        }

        // Top two bits set (11xxxxxx) => 2-byte compression pointer
        if ((b & 0xC0) == 0xC0)
        {
            if (pos + 1 >= packet.size())
            {
                return false; // Truncated pointer
            }
            if (++jumps > max_jumps)
            {
                return false; // Pointer loop or excessive indirection
            }

            uint16_t target = (static_cast<uint16_t>(b & 0x3F) << 8) |
                              static_cast<uint16_t>(packet[pos + 1]);

            if (target >= packet.size())
            {
                return false; // Out-of-bounds pointer target
            }

            if (!jumped)
            {
                cursor = pos + 2; // Pointer consumes 2 bytes in the current stream
                jumped = true;
            }

            pos = target; // Follow pointer from start of DNS message
            continue;
        }

        // Reject other reserved label encodings (01xxxxxx or 10xxxxxx)
        if ((b & 0xC0) != 0)
        {
            return false;
        }

        // Standard label: b bytes (1..63)
        uint8_t label_len = b;
        if (label_len > 63 || pos + 1 + label_len > packet.size())
        {
            return false;
        }

        if (!out_name.empty())
        {
            out_name.push_back('.');
        }
        out_name.append(reinterpret_cast<const char *>(packet.data() + pos + 1), label_len);

        if (out_name.size() > 253)
        {
            return false; // Exceeds max domain name length
        }

        pos += 1 + label_len;
    }
    return true;
}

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

size_t parseDnsResponse(const std::vector<uint8_t> &response,
                        uint16_t expectedQueryId,
                        std::vector<DNSAnswerHeader> &answers,
                        DNSHeader &currentDNSHeader)
{
    std::cout << "Parsing DNS response of size: " << response.size() << " bytes\n";
    answers.clear();
    if (response.size() < sizeof(DNSHeader))
    {
        std::cerr << "DNS response is shorter than its header\n";
        return -1;
    }

    // Validate the transaction ID before interpreting any answer records.
    const auto *header = reinterpret_cast<const DNSHeader *>(response.data());
    if (ntohs(header->id) != expectedQueryId)
    {
        std::cerr << "DNS response has an unexpected query ID\n";
        return -1;
    }

    std::cout << "DNS response is valid\n";

    const uint16_t flags = ntohs(header->flags);
    // checking RCODE
    if ((flags & 0x000F) != 0)
    {
        std::cerr << "DNS server returned error code: " << (flags & 0x000F) << '\n';
        return -1;
    }

    const uint16_t QDCOUNT = ntohs(header->qncount);
    const uint16_t ANCOUNT = ntohs(header->ancount);
    const uint16_t NSCOUNT = ntohs(header->nscount);
    const uint16_t ARCOUNT = ntohs(header->aacount);
    currentDNSHeader = *header;

    std::cout << QDCOUNT << "   " << ANCOUNT << "   " << NSCOUNT << "   " << ARCOUNT << std::endl;

    // The answer section follows the question name, type, and class.
    size_t offset = sizeof(DNSHeader);
    if (!skipDnsName(response, offset) || offset + sizeof(DNSQFooter) > response.size())
    {
        std::cerr << "DNS response contains an invalid question\n";
        return -1;
    }

    offset += sizeof(DNSQFooter);

    for (uint16_t i = 0; i < ANCOUNT + NSCOUNT + ARCOUNT; ++i)
    {
        std::string name;
        if (!readDnsName(response, offset, name))
        {
            std::cerr << "DNS response contains an invalid answer\n";
            return -1;
        }
        if (offset + sizeof(DNSRecordFixedHeader) > response.size())
        {
            std::cerr << "DNS response contains truncated answer header\n";
            return 0;
        }
        const auto *answer = reinterpret_cast<const DNSRecordFixedHeader *>(response.data() + offset);

        const uint16_t type = ntohs(answer->type);
        const uint16_t dnsClass = ntohs(answer->dnsClass);
        const uint32_t ttl = ntohl(answer->ttl);
        const uint16_t dataLength = ntohs(answer->rdlength);

        offset += sizeof(type) + sizeof(dnsClass) + sizeof(ttl) + sizeof(dataLength);
        if (offset + dataLength > response.size())
        {
            std::cout << "Offset: " << offset << " Data Length: " << dataLength << " Response Size: " << response.size() << std::endl;
            std::cerr << "DNS response contains truncated answer data\n";
            return -1;
        }

        // Only A records contain four raw bytes that can be formatted as IPv4.
        if (type == 1 && dataLength == 4)
        {
            char address[INET_ADDRSTRLEN]{};
            if (inet_ntop(AF_INET, response.data() + offset, address, sizeof(address)) != nullptr)
            {
                std::vector<uint8_t> rdata(
                    response.data() + offset,
                    response.data() + offset + dataLength);
                answers.push_back({name, type, dnsClass, ttl, dataLength, std::move(rdata), offset});
            }
            else
            {
                std::cout << "Failed to read A record address from DNS response\n";
            }
        }
        else if (type == 2) // NS record
        {
            std::string nsName;
            size_t nsOffset = offset;
            if (readDnsName(response, nsOffset, nsName))
            {
                std::vector<uint8_t> rdata(
                    response.data() + offset,
                    response.data() + offset + dataLength);
                answers.push_back({name, type, dnsClass, ttl, dataLength, std::move(rdata), offset});
            }
            else
            {
                std::cout << "Failed to read NS record name from DNS response\n";
            }
        }
        else if (type == 15) // MX record
        {
            if (dataLength < 2)
            {
                std::cerr << "DNS response contains truncated MX record data\n";
                return -1;
            }
            uint16_t preference = ntohs(*reinterpret_cast<const uint16_t *>(response.data() + offset));
            std::string exchange;
            size_t exchangeOffset = offset + 2;
            if (readDnsName(response, exchangeOffset, exchange))
            {
                std::vector<uint8_t> rdata(
                    response.data() + offset,
                    response.data() + offset + dataLength);
                answers.push_back({name, type, dnsClass, ttl, dataLength, std::move(rdata), offset});
            }
            else
            {
                std::cout << "Failed to read MX record exchange name from DNS response\n";
            }
        }
        // Read AAAA records, which contain sixteen raw bytes that can be formatted as IPv6.
        else if (type == 28 && dataLength == 16)
        {
            char address[INET6_ADDRSTRLEN]{};
            if (inet_ntop(AF_INET6, response.data() + offset, address, sizeof(address)) != nullptr)
            {
                std::vector<uint8_t> rdata(
                    response.data() + offset,
                    response.data() + offset + dataLength);
                answers.push_back({name, type, dnsClass, ttl, dataLength, std::move(rdata), offset});
            }
            else
            {
                std::cout << "Failed to read AAAA record address from DNS response\n";
            }
        }
        // Read CNAME records, which contain a domain name that can be resolved to an A record.
        else if (type == 5)
        {
            std::string cname;
            size_t cnameOffset = offset;
            if (readDnsName(response, cnameOffset, cname))
            {
                std::vector<uint8_t> rdata(
                    response.data() + offset,
                    response.data() + offset + dataLength);
                answers.push_back({name, type, dnsClass, ttl, dataLength, std::move(rdata), offset});
            }
            else
            {
                std::cout << "Failed to read CNAME record name from DNS response\n";
            }
        }
        else
        {
            std::cerr << "DNS response contains unsupported record type: " << type << '\n';
        }
        offset += dataLength;
    }
    return answers.size();
}
