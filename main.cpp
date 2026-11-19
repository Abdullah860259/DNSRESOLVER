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
    const std::vector<uint8_t> request = buildDnsQuery(domain, queryId, true);
    std::vector<uint8_t> response;

    // Implement round robin for the root servers to avoid overloading a single server.
    size_t rootServerIndex = std::rand() % rootDnsServers().size();
    std::string rootServerAddress = rootDnsServers()[rootServerIndex];
    if (!queryDnsServer(rootServerAddress, request, response))
    {
        std::cerr << "Failed to query the root DNS server: " << rootServerAddress << "\n";
        return 1;
    }
    // The parser also validates the response before exposing answer records.
    std::vector<DnsAnswer> answers;
    switch (parseDnsResponse(response, queryId, answers))
    {
    case -1:
        std::cerr << "Failed to parse the DNS response from: " << rootServerAddress << "\n";
        return 1;
        break;
    case 1:
        std::cerr << "DNS response from " << rootServerAddress
                  << " contains authority records, which are not supported\n";
        break;
    case 9:
        std::cerr << "DNS response from " << rootServerAddress
                  << " contains answer records, but no authority records\n";
        break;
    default:
        break;
    }
    std::cout << "Update: Successfully queried " << domain << " from root DNS server: "
              << rootServerAddress << "\n";
    std::cout << "Received " << response.size() << " bytes from the root DNS server\n";
    for (const DnsAnswer &answer : answers)
    {
        std::cout << "IPv4 Address: " << answer.address << " | TTL: "
                  << answer.ttl << "s\n";
    }
    return 0;
}