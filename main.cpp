#include "API.hpp"
#include "parser.hpp"
#include "query.hpp"
#include "servers.hpp"
#include "dns_types.hpp"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdlib>
#include <iostream>
#include <vector>

void printAllAnswers(const std::vector<DNSAnswerHeader> &answers)
{
    for (const DNSAnswerHeader &answer : answers)
    {
        std::cout << "Answer: ";
        char ipStr[INET_ADDRSTRLEN]{};
        if (answer.type == 1 && answer.rdata.size() == 4 &&
            inet_ntop(AF_INET, answer.rdata.data(), ipStr, sizeof(ipStr)) != nullptr)
        {
            std::cout << "IPv4 Address: " << ipStr << " | TTL: " << answer.ttl << "s\n";
        }
        // Handle other record types (e.g., AAAA, CNAME) as needed.
        else if (answer.type == 28 && answer.rdata.size() == 16)
        {
            char ipStr6[INET6_ADDRSTRLEN]{};
            if (inet_ntop(AF_INET6, answer.rdata.data(), ipStr6, sizeof(ipStr6)) != nullptr)
            {
                std::cout << "IPv6 Address: " << ipStr6 << " | TTL: " << answer.ttl << "s\n";
            }
        }
        else if (answer.type == 5) // CNAME record
        {
            std::string cname;
            size_t cnameOffset = 0;
            if (readDnsName(answer.rdata, cnameOffset, cname))
            {
                std::cout << "CNAME: " << cname << " | TTL: " << answer.ttl << "s\n";
            }
        }
        else if (answer.type == 15) // MX record
        {
            if (answer.rdata.size() < 2)
            {
                std::cerr << "DNS response contains truncated MX record data\n";
                continue;
            }
            uint16_t preference = ntohs(*reinterpret_cast<const uint16_t *>(answer.rdata.data()));
            std::string exchange;
            size_t exchangeOffset = 2; // Skip the preference field
            if (readDnsName(answer.rdata, exchangeOffset, exchange))
            {
                std::cout << "MX Record: Preference: " << preference
                          << ", Exchange: " << exchange
                          << " | TTL: " << answer.ttl << "s\n";
            }
        }
        else if (answer.type == 2) // NS record
        {
            std::string nsName;
            size_t nsOffset = 0;
            if (readDnsName(answer.rdata, nsOffset, nsName))
            {
                std::cout << "NS Record: " << nsName << " | TTL: " << answer.ttl << "s\n";
            }
        }
        else if (answer.type == 6) // SOA record
        {
            std::string mname, rname;
            size_t mnameOffset = 0, rnameOffset = 0;
            if (readDnsName(answer.rdata, mnameOffset, mname) &&
                readDnsName(answer.rdata, rnameOffset, rname))
            {
                std::cout << "SOA Record: MNAME: " << mname
                          << ", RNAME: " << rname
                          << " | TTL: " << answer.ttl << "s\n";
            }
        }
        else
        {
            std::cout << "Received unsupported record type: " << answer.type
                      << " | TTL: " << answer.ttl << "s\n";
        }
    }
}

bool queryNameServer(const std::string &server, const std::string &domain, uint16_t queryId, std::vector<DNSAnswerHeader> &answers)
{
    const std::vector<uint8_t> request = buildDnsQuery(domain, queryId, true);
    std::vector<uint8_t> response;

    if (!queryDnsServer(server, request, response))
    {
        std::cerr << "Failed to query the DNS server: " << server << "\n";
        return false;
    }

    switch (parseDnsResponse(response, queryId, answers))
    {
    case -1:
        std::cerr << "Failed to parse the DNS response from: " << server << "\n";
        return false;
    default:
        std::cerr << "Unexpected DNS response from: " << server << "\n";
        break;
    }
    return true;
}

std::string getNextServerFromAnswers(const std::vector<DNSAnswerHeader> &answers, size_t attempts)
{
    for (const DNSAnswerHeader &answer : answers)
    {
        if (answer.type == 2) // NS record
        {
            attempts--;
            if (attempts > 0)
            {
                continue; // Skip to the next NS record if we have more attempts left
            }
            std::string nsName;
            size_t nsOffset = 0;
            if (readDnsName(answer.rdata, nsOffset, nsName))
            {
                std::cout << "Next NS server to query: " << nsName << "\n";
                return nsName;
            }
        }
    }
    std::cerr << "No NS records found in the answers.\n";
    return "";
}

bool getIpOfNSserver(const std::string &nsName, std::string &ipAddress, const std::vector<DNSAnswerHeader> &answers)
{
    for (const DNSAnswerHeader &answer : answers)
    {
        std::cout << "Checking answer: " << answer.name << " Type: " << answer.type << " RDATA: "<< "\n";
        //print the string of the rdata
        std::string ipStr;
        std::cout << "RDATA: ";
        for (const auto &byte : answer.rdata)
        {
            std::cout << std::hex << static_cast<int>(byte) << " ";
        }
        std::cout << "\n";
        if (answer.type == 1 && answer.name == nsName) // A record
        {
            std::string name;
            size_t offset = 0;
            char ipStr[INET_ADDRSTRLEN]{};
            if (inet_ntop(AF_INET, answer.rdata.data(), ipStr, sizeof(ipStr)) != nullptr)
            {
                ipAddress = ipStr;
                std::cout << "Resolved NS server " << nsName << " to IP: " << ipAddress << "\n";
                return true;
            }
        }
    }
    return false;
}

int main()
{
    // Start the lookup at a root server instead of using a recursive public resolver.
    const std::string domain = "www.abdullahanwar.tech";
    const uint16_t queryId = static_cast<uint16_t>(std::rand());
    const std::vector<uint8_t> request = buildDnsQuery(domain, queryId, true);
    std::vector<uint8_t> response;

    // Implement round robin for the root servers to avoid overloading a single server.
    size_t rootServerIndex = std::rand() % rootDnsServers().size();
    std::cout << "Querying root DNS server: " << rootDnsServers()[rootServerIndex] << " for domain: " << domain << "\n";
    std::string rootServerAddress = rootDnsServers()[rootServerIndex];
    if (!queryDnsServer(rootServerAddress, request, response))
    {
        std::cerr << "Failed to query the root DNS server: " << rootServerAddress << "\n";
        return 1;
    }
    // The parser also validates the response before exposing answer records.
    std::vector<DNSAnswerHeader> answers;
    switch (parseDnsResponse(response, queryId, answers))
    {
    case -1:
        std::cerr << "Failed to parse the DNS response from: " << rootServerAddress << "\n";
        return 1;
        break;
    default:
        std::cerr << "Unexpected DNS response from: " << rootServerAddress << "\n";
        break;
    }
    std::cout << "Update: Successfully queried " << domain << " from root DNS server: "
              << rootServerAddress << "\n";
    std::cout << "Received " << response.size() << " bytes from the root DNS server\n";
    std::cout << "Answer records received: " << answers.size() << "\n";
    printAllAnswers(answers);

    size_t recursiveAttempts = 0;
    while (!answers.empty() && recursiveAttempts < 10)
    {
        if (answers[recursiveAttempts].type == 1) // A record
        {
            std::cout << "Final resolved IPv4 address for " << domain << ": ";
            char ipStr[INET_ADDRSTRLEN]{};
            if (inet_ntop(AF_INET, answers[recursiveAttempts].rdata.data(), ipStr, sizeof(ipStr)) != nullptr)
            {
                std::cout << ipStr << "\n";
            }
            else
            {
                std::cerr << "Failed to convert the IPv4 address to string format.\n";
            }
            break;
        }
        else if (answers[recursiveAttempts].type == 28) // AAAA record
        {
            std::cout << "Final resolved IPv6 address for " << domain << ": ";
            char ipStr6[INET6_ADDRSTRLEN]{};
            if (inet_ntop(AF_INET6, answers[recursiveAttempts].rdata.data(), ipStr6, sizeof(ipStr6)) != nullptr)
            {
                std::cout << ipStr6 << "\n";
            }
            else
            {
                std::cerr << "Failed to convert the IPv6 address to string format.\n";
            }
            break;
        }
        recursiveAttempts++;
        std::string nextServer = getNextServerFromAnswers(answers, recursiveAttempts);
        if (nextServer.empty())
        {
            std::cerr << "Failed to get the next DNS server to query.\n";
            break;
        }
        std::cout << "Querying the next DNS server: " << nextServer << "\n";
        const uint16_t newQueryId = static_cast<uint16_t>(std::rand());
        const std::vector<uint8_t> newRequest = buildDnsQuery(domain, newQueryId, true);
        std::string nextServerAddress;
        if (!getIpOfNSserver(nextServer, nextServerAddress, answers))
        {
            std::cerr << "Failed to get the IP address of the next DNS server: " << nextServer << "\n";
            break;
        }
        if (!queryNameServer(nextServerAddress, domain, newQueryId, answers))
        {
            std::cerr << "Failed to query the next DNS server: " << nextServer << "\n";
            break;
        }
    }
    return 0;
}