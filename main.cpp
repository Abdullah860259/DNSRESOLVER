#include "API.hpp"
#include "parser.hpp"
#include "query.hpp"
#include "servers.hpp"

#include <cstdlib>
#include <iostream>
#include <vector>

int main()
{
    // Start the lookup at a root server instead of using a recursive public resolver.
    const std::string domain = "www.abdullahanwar.tech";
    const uint16_t queryId = static_cast<uint16_t>(std::rand());
    const std::vector<uint8_t> request = buildDnsQuery(domain, queryId);
    std::vector<uint8_t> response;

    if (!queryDnsServer(rootDnsServers().front(), request, response))
    {
        return 1;
    }

    // The parser also validates the response before exposing answer records.
    std::vector<DnsAnswer> answers;
    if (!parseDnsResponse(response, queryId, answers))
    {
        return 1;
    }

    std::cout << "Received " << response.size() << " bytes from the root DNS server\n";
    for (const DnsAnswer &answer : answers)
    {
        std::cout << "IPv4 Address: " << answer.address << " | TTL: "
                  << answer.ttl << "s\n";
    }
    return 0;
}