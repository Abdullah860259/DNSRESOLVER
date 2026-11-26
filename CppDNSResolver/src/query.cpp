#include "dns/query.hpp"

#include "dns/dns_types.hpp"
    
#include <iostream>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
#else
    #include <arpa/inet.h>   // inet_pton(), inet_ntop(), htons(), ntohs(), htonl(), ntohl()
#endif

namespace
{
void encodeDomainName(std::vector<uint8_t> &buffer, const std::string &domain)
{
    // DNS names are encoded as length-prefixed labels, followed by a root label.
    size_t start = 0;
    while (start < domain.size())
    {
        const size_t dot = domain.find('.', start);
        const size_t end = dot == std::string::npos ? domain.size() : dot;
        const size_t labelLength = end - start;

        if (labelLength > 63)
        {
            std::cout << "Label length exceeds 63 characters: " << domain.substr(start, labelLength) << "\n";
            return;
        }

        buffer.push_back(static_cast<uint8_t>(labelLength));
        buffer.insert(buffer.end(), domain.begin() + static_cast<std::ptrdiff_t>(start),
                      domain.begin() + static_cast<std::ptrdiff_t>(end));

        if (dot == std::string::npos)
        {
            break;
        }
        start = dot + 1;
    }
    buffer.push_back(0); // Terminates the fully qualified domain name.
}
}

std::vector<uint8_t> buildDnsQuery(const std::string &domain,
                                   uint16_t queryId,
                                   bool recursionDesired)
{
    std::vector<uint8_t> packet;

    // The root servers must receive an iterative query, so RD is disabled by default.
    DNSHeader header{};
    header.id = htons(queryId);
    header.flags = htons(recursionDesired ? 0x0100 : 0);
    header.qncount = htons(1);

    const auto *headerBytes = reinterpret_cast<const uint8_t *>(&header);
    packet.insert(packet.end(), headerBytes, headerBytes + sizeof(header));
    encodeDomainName(packet, domain);

    // Query type A and class IN request an IPv4 Internet address.
    DNSQFooter footer{};
    footer.qtype = htons(1);
    footer.qclass = htons(1);
    const auto *footerBytes = reinterpret_cast<const uint8_t *>(&footer);
    packet.insert(packet.end(), footerBytes, footerBytes + sizeof(footer));

    return packet;
}
