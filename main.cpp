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
#include <time.h>

bool callRootServer(const std::string &domain, uint16_t queryId, std::string &ipAddress);
std::string getNextServerFromAnswers(const std::vector<DNSAnswerHeader> &answers, const std::string &prevServer);
bool getIpOfNSserver(const std::string &nsName, std::string &ipAddress, const std::vector<DNSAnswerHeader> &answers, const DNSHeader &currentDNSHeader);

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

bool isRequiredAnswerRecordPresent(const std::vector<DNSAnswerHeader> &answers, const std::string &ipAddress, const std::string &domain)
{
    for (const DNSAnswerHeader &answer : answers)
    {
        if ((answer.type == 1 || answer.type == 28) && answer.name == domain)
        {
            char ipStr[INET6_ADDRSTRLEN]{};
            if (answer.type == 1 && inet_ntop(AF_INET, answer.rdata.data(), ipStr, sizeof(ipStr)) != nullptr)
            {
                if (ipAddress == ipStr)
                {
                    return true;
                }
            }
            else if (answer.type == 28 && inet_ntop(AF_INET6, answer.rdata.data(), ipStr, sizeof(ipStr)) != nullptr)
            {
                if (ipAddress == ipStr)
                {
                    return true;
                }
            }
        }
    }
    return false;
}

bool callCustomServer(const std::string &server, const std::string &domain, const std::string &ipAddress)
{
    const uint16_t queryId = static_cast<uint16_t>(std::rand());
    const std::vector<uint8_t> request = buildDnsQuery(domain, queryId, true);
    std::vector<uint8_t> response;
    std::vector<DNSAnswerHeader> answers;
    DNSHeader currentDNSHeader;

    if (!queryDnsServer(server, request, response))
    {
        std::cerr << "Failed to query the DNS server: " << server << "\n";
        return false;
    }
    switch (parseDnsResponse(response, queryId, answers, currentDNSHeader))
    {
    case static_cast<size_t>(-1):
        std::cerr << "Failed to parse the DNS response from: " << server << "\n";
        return false;
    }
    printAllAnswers(answers);
    if (isRequiredAnswerRecordPresent(answers, ipAddress, domain))
    {
        std::cout << "Required answer record is present in the answers from server: " << server << "\n";
        return true;
    }
    std::cout << "Required answer record is NOT present in the answers from server: " << server << "\n";
    if (ntohs(currentDNSHeader.nscount) == 0 && ntohs(currentDNSHeader.aacount) == 0)
    {
        std::cerr << "No NS or additional records found in the DNS response from server: " << server << ". Cannot proceed with recursion.\n";
        return false;
    }
    if (ntohs(currentDNSHeader.nscount) == 0)
    {
        std::cerr << "No NS records found in the DNS response from server: " << server << ". Cannot proceed with recursion.\n";
        return false;
    }
    std::string prevServer = "";
    for (size_t i = 0; i < ntohs(currentDNSHeader.nscount); ++i)
    {
        std::string nextServer = getNextServerFromAnswers(answers, prevServer);
        if (nextServer.empty())
        {
            std::cerr << "Failed to get the next DNS server to query from server: " << server << "\n";
            return false;
        }
        std::cout << "Querying the next DNS server: " << nextServer << "\n";
        std::string nextServerAddress = "";
        if (ntohs(currentDNSHeader.aacount) > 0)
        {
            if (!getIpOfNSserver(nextServer, nextServerAddress, answers, currentDNSHeader))
            {
                std::cerr << "Failed to get the IP address of the next DNS server: " << nextServer << "\n";
            }
        }
        else
        {
            std::cout << "No additional records found for NS server: " << nextServer << ". Cannot proceed with recursion.\n";
        }
        if (nextServerAddress.empty())
        {
            std::cout << "calling root server for next server address for next server " << nextServer << "\n";
            if (!callRootServer(nextServer, static_cast<uint16_t>(std::rand()), nextServerAddress))
            {
                std::cerr << "Failed to resolve the next DNS server: " << nextServer << "\n";
                return false;
            }
        }
        std::cout << "received response from root server for next server address: " << nextServerAddress << "\n";
    }
    return true;
}

std::string getNextServerFromAnswers(const std::vector<DNSAnswerHeader> &answers, const std::string &prevServer)
{
    bool foundPrevServer = false;
    for (const DNSAnswerHeader &answer : answers)
    {
        if (answer.type == 2) // NS record
        {
            std::string nsName;
            size_t offset = 0;
            if (prevServer.empty())
            {
                if (readDnsName(answer.rdata, offset, nsName))
                {
                    return nsName;
                }
            }
            if (readDnsName(answer.rdata, offset, nsName))
            {
                if (nsName == prevServer)
                {
                    foundPrevServer = true;
                }
                else if (foundPrevServer)
                {
                    return nsName;
                }
            }
            else
            {
                std::cout << "Failed to read NS record name from DNS response\n";
            }
        }
    }
    std::cout << "No NS records found in the answers.\n";
    return "";
}

bool getIpOfNSserver(const std::string &nsName, std::string &ipAddress, const std::vector<DNSAnswerHeader> &answers, const DNSHeader &currentDNSHeader)
{
    for (size_t i = (ntohs(currentDNSHeader.ancount) + ntohs(currentDNSHeader.nscount)); i < (ntohs(currentDNSHeader.ancount) + ntohs(currentDNSHeader.nscount) + ntohs(currentDNSHeader.aacount)); ++i)
    {
        const DNSAnswerHeader &answer = answers[i];

        std::cout << "Checking answer: " << answer.name << " Type: " << answer.type << " RDATA: " << "\n";
        // print the string of the rdata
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
    std::cout << "Failed to resolve NS server " << nsName << " to an IP address from the answers.\n";
    return false;
}

bool callRootServer(const std::string &domain, uint16_t queryId, std::string &ipAddress)
{
    size_t rootServerIndex = std::rand() % rootDnsServers().size();
    std::cout << "Querying root DNS server: " << rootDnsServers()[rootServerIndex] << " for domain: " << domain << "with rootServerIndex: " << rootServerIndex << "\n";
    std::string rootServerAddress = rootDnsServers()[rootServerIndex];
    std::vector<uint8_t> response;
    if (!queryDnsServer(rootServerAddress, buildDnsQuery(domain, queryId, false), response))
    {
        std::cerr << "Failed to query the root DNS server: " << rootServerAddress << "\n";
        return false;
    }
    std::cout << "Update: Successfully queried " << domain << " from root DNS server: "
              << rootServerAddress << "\n";
    DNSHeader currentDNSHeader;
    std::vector<DNSAnswerHeader> answers;
    switch (parseDnsResponse(response, queryId, answers, currentDNSHeader))
    {
    case static_cast<size_t>(-1):
        std::cerr << "Failed to parse the DNS response from: " << rootServerAddress << "\n";
        return false;
        break;
    }
    std::cout << "I got ANCOUNT: " << ntohs(currentDNSHeader.ancount) << " NSCOUNT: " << ntohs(currentDNSHeader.nscount) << " ARCOUNT: " << ntohs(currentDNSHeader.aacount) << "\n";
    std::cout << "Received " << response.size() << " bytes from the root DNS server\n";
    std::cout << "Answer records received: " << answers.size() << "\n";
    printAllAnswers(answers);
    if (isRequiredAnswerRecordPresent(answers, ipAddress, domain))
    {
        std::cout << "Required answer record is for domain " << domain << " present in the answers.\n";
        return true;
    }
    std::cout << "Required answer record is NOT present in the answers.\n";
    if (ntohs(currentDNSHeader.nscount == 0) && ntohs(currentDNSHeader.aacount) == 0)
    {
        std::cerr << "No NS or additional records found in the DNS response. Cannot proceed with recursion.\n";
        return false;
    }
    if (ntohs(currentDNSHeader.nscount) == 0)
    {
        std::cerr << "No NS records found in the DNS response. Cannot proceed with recursion.\n";
        return false;
    }
    std::cout << "NS records found in the DNS response. Proceeding with recursion.\n";
    std::string prevServer = "";
    for (size_t i = 0; i < ntohs(currentDNSHeader.nscount); ++i)
    {
        std::string nextServer = getNextServerFromAnswers(answers, prevServer);
        if (nextServer.empty())
        {
            std::cerr << "Failed to get the next DNS server to query.\n";
            return false;
        }
        std::cout << "Querying the next DNS server: " << nextServer << "\n";
        std::string nextServerAddress = "";
        if (ntohs(currentDNSHeader.aacount) > 0)
        {
            if (!getIpOfNSserver(nextServer, nextServerAddress, answers, currentDNSHeader))
            {
                std::cerr << "Failed to get the IP address of the next DNS server: " << nextServer << "\n";
            }
        }
        else
        {
            std::cout << "No additional records found for NS server: " << nextServer << ". Cannot proceed with recursion.\n";
        }
        if (nextServerAddress.empty())
        {
            std::cout << "calling root server for next server address for next server " << nextServer << "\n";
            if (!callRootServer(nextServer, static_cast<uint16_t>(std::rand()), nextServerAddress))
            {
                std::cerr << "Failed to resolve the next DNS server: " << nextServer << "\n";
                return false;
            }
            std::cout << "received response from root server for next server address: " << nextServerAddress << "\n";
        }
        if (nextServerAddress.empty())
        {
            std::cerr << "Failed to get the IP address of the next DNS server: " << nextServer << "\n";
            return false;
        }
        if (!callCustomServer(nextServerAddress, domain, ipAddress))
        {
            std::cerr << "Failed to query the next DNS server: " << nextServerAddress << "\n";
            return false;
        }
        prevServer = nextServer;
    }

    // size_t recursiveAttempts = 0;
    // while (!answers.empty() && recursiveAttempts < 10)
    // {
    //     if (answers[recursiveAttempts].type == 1) // A record
    //     {
    //         std::cout << "Final resolved IPv4 address for " << domain << ": ";
    //         char ipStr[INET_ADDRSTRLEN]{};
    //         if (inet_ntop(AF_INET, answers[recursiveAttempts].rdata.data(), ipStr, sizeof(ipStr)) != nullptr)
    //         {
    //             std::cout << ipStr << "\n";
    //         }
    //         else
    //         {
    //             std::cerr << "Failed to convert the IPv4 address to string format.\n";
    //         }
    //         break;
    //     }
    //     else if (answers[recursiveAttempts].type == 28) // AAAA record
    //     {
    //         std::cout << "Final resolved IPv6 address for " << domain << ": ";
    //         char ipStr6[INET6_ADDRSTRLEN]{};
    //         if (inet_ntop(AF_INET6, answers[recursiveAttempts].rdata.data(), ipStr6, sizeof(ipStr6)) != nullptr)
    //         {
    //             std::cout << ipStr6 << "\n";
    //         }
    //         else
    //         {
    //             std::cerr << "Failed to convert the IPv6 address to string format.\n";
    //         }
    //         break;
    //     }
    //     recursiveAttempts++;
    //     std::string nextServer = getNextServerFromAnswers(answers, recursiveAttempts);
    //     if (nextServer.empty())
    //     {
    //         std::cerr << "Failed to get the next DNS server to query.\n";
    //         break;
    //     }
    //     std::cout << "Querying the next DNS server: " << nextServer << "\n";
    //     const uint16_t newQueryId = static_cast<uint16_t>(std::rand());
    //     const std::vector<uint8_t> newRequest = buildDnsQuery(domain, newQueryId, true);
    //     std::string nextServerAddress;
    //     if (!getIpOfNSserver(nextServer, nextServerAddress, answers))
    //     {
    //         std::cerr << "Failed to get the IP address of the next DNS server: " << nextServer << "\n";
    //         break;
    //     }
    //     if (!queryNameServer(nextServerAddress, domain, newQueryId, answers))
    //     {
    //         std::cerr << "Failed to query the next DNS server: " << nextServer << "\n";
    //         break;
    //     }
    // }
    // if (answers.empty())
    // {
    //     std::cerr << "No answers received after querying DNS server : " << rootServerAddress << "For domain :" << domain << "\n";
    //     return false;
    // }
    return true;
}

int main()
{
    srand(static_cast<unsigned int>(time(nullptr))); // Seed the random number generator
    // Start the lookup at a root server instead of using a recursive public resolver.
    const std::string domain = "www.abdullahanwar.tech";
    const uint16_t queryId = static_cast<uint16_t>(std::rand());
    std::string ipAddress;
    if (!callRootServer(domain, queryId, ipAddress))
    {
        std::cerr << "Failed to resolve the domain: " << domain << "\n";
        return 1;
    }
    return 0;
}