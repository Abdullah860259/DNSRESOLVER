#include "httplib.h"
#include "dns/api.hpp"
#include "dns/parser.hpp"
#include "dns/query.hpp"
#include "dns/servers.hpp"
#include "dns/dns_types.hpp"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdlib>
#include <iostream>
#include <vector>
#include <string>
#include <time.h>
#include <algorithm>
#include <mutex>

bool callRootServer(const std::string &domain, uint16_t queryId, std::string &ipAddress, int &hops);
std::string getNextServerFromAnswers(const std::vector<DNSAnswerHeader> &answers, const std::vector<uint8_t> &fullResponse, const std::string &prevServer);
bool getIpOfNSserver(const std::string &nsName, std::string &ipAddress, const std::vector<DNSAnswerHeader> &answers, const DNSHeader &currentDNSHeader);

void printAllAnswers(const std::vector<DNSAnswerHeader> &answers, const std::vector<uint8_t> &fullResponse)
{
    for (const DNSAnswerHeader &answer : answers)
    {
        std::cout << "Answer: ";
        if (answer.type == 1 && answer.rdata.size() == 4) // A record (no name inside RDATA, use answer.rdata)
        {
            char ipStr[INET_ADDRSTRLEN]{};
            if (inet_ntop(AF_INET, answer.rdata.data(), ipStr, sizeof(ipStr)) != nullptr)
            {
                std::cout << "IPv4 Address: " << ipStr << " | TTL: " << answer.ttl << "s\n";
            }
        }
        else if (answer.type == 28 && answer.rdata.size() == 16) // AAAA record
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
            size_t cnameOffset = answer.rdataOffset;
            if (readDnsName(fullResponse, cnameOffset, cname))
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
            size_t exchangeOffset = answer.rdataOffset + 2; // Skip the 2-byte preference field in the full packet
            if (readDnsName(fullResponse, exchangeOffset, exchange))
            {
                std::cout << "MX Record: Preference: " << preference
                          << ", Exchange: " << exchange
                          << " | TTL: " << answer.ttl << "s\n";
            }
        }
        else if (answer.type == 2) // NS record
        {
            std::string nsName;
            size_t nsOffset = answer.rdataOffset;
            if (readDnsName(fullResponse, nsOffset, nsName))
            {
                std::cout << "NS Record: " << nsName << " | TTL: " << answer.ttl << "s\n";
            }
        }
        else if (answer.type == 6) // SOA record
        {
            std::string mname, rname;
            size_t soaOffset = answer.rdataOffset;
            // Pass the SAME soaOffset variable so rname starts where mname finished
            if (readDnsName(fullResponse, soaOffset, mname) &&
                readDnsName(fullResponse, soaOffset, rname))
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

bool isRequiredAnswerRecordPresent(const std::vector<DNSAnswerHeader> &answers, std::string &ipAddress, const std::string &domain)
{
    for (const DNSAnswerHeader &answer : answers)
    {
        if ((answer.type == 1 || answer.type == 28) && answer.name == domain)
        {
            char ipStr[INET6_ADDRSTRLEN]{};
            if (answer.type == 1 && inet_ntop(AF_INET, answer.rdata.data(), ipStr, sizeof(ipStr)) != nullptr)
            {
                ipAddress = ipStr;
                return true;
            }
            else if (answer.type == 28 && inet_ntop(AF_INET6, answer.rdata.data(), ipStr, sizeof(ipStr)) != nullptr)
            {
                ipAddress = ipStr;
                return true;
            }
        }
    }
    return false;
}

bool callCustomServer(const std::string &server, const std::string &domain, std::string &ipAddress, int &hops)
{
    hops++;
    const uint16_t queryId = static_cast<uint16_t>(std::rand());
    const std::vector<uint8_t> request = buildDnsQuery(domain, queryId, false);
    std::vector<uint8_t> response;
    std::vector<DNSAnswerHeader> answers;
    DNSHeader currentDNSHeader;
    // Log the server being queried and the domain in blue color for visibility
    std::cout << "\033[1;34m"; // Set text color to blue
    std::cout << "Querying custom DNS server: " << server << " for domain: " << domain << "\n";
    std::cout << "\033[0m"; // Reset text color to default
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
    printAllAnswers(answers, response);
    if (isRequiredAnswerRecordPresent(answers, ipAddress, domain))
    {
        std::cout << "Required answer record is present in the answers from server: " << server << "\n";
        return true;
    }
    // Check for a CNAME record for the requested domain
    for (const DNSAnswerHeader &answer : answers)
    {
        if (answer.type == 5 && answer.name == domain)
        {
            std::string cnameTarget;
            size_t cnameOffset = answer.rdataOffset;
            if (readDnsName(response, cnameOffset, cnameTarget))
            {
                std::cout << "Following CNAME: " << domain << " -> " << cnameTarget << "\n";
                return callRootServer(cnameTarget, static_cast<uint16_t>(std::rand()), ipAddress, hops);
            }
        }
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
        std::string nextServer = getNextServerFromAnswers(answers, response, prevServer);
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
            if (!callRootServer(nextServer, static_cast<uint16_t>(std::rand()), nextServerAddress, hops))
            {
                std::cerr << "Failed to resolve the next DNS server: " << nextServer << "\n";
                prevServer = nextServer;
                continue;
            }
            std::cout << "received response from root server for next server address: " << nextServerAddress << "\n";
        }

        // Now actually query the authoritative server (e.g., 45.83.248.244) for `domain`
        if (callCustomServer(nextServerAddress, domain, ipAddress, hops))
        {
            return true;
        }
        prevServer = nextServer;
    }
    return false;
}

std::string getNextServerFromAnswers(const std::vector<DNSAnswerHeader> &answers,
                                     const std::vector<uint8_t> &fullResponse,
                                     const std::string &prevServer)
{
    bool foundPrevServer = false;
    for (const DNSAnswerHeader &answer : answers)
    {
        if (answer.type == 2) // NS record
        {
            std::string nsName;
            size_t offset = answer.rdataOffset;
            if (readDnsName(fullResponse, offset, nsName))
            {
                if (prevServer.empty())
                {
                    return nsName;
                }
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
    for (size_t i = (ntohs(currentDNSHeader.ancount) + ntohs(currentDNSHeader.nscount)); i < (std::min)(answers.size(), static_cast<size_t>(ntohs(currentDNSHeader.ancount) + ntohs(currentDNSHeader.nscount) + ntohs(currentDNSHeader.aacount))); ++i)
    {
        const DNSAnswerHeader &answer = answers[i];

        std::cout << "Checking answer: " << answer.name << " Type: " << answer.type << " RDATA: " << "\n";
        // print the string of the rdata
        std::string ipStr;
        std::cout << "RDATA: ";
        for (const auto &byte : answer.rdata)
        {
            std::cout << std::hex << static_cast<int>(byte) << " ";
            std::cout << std::dec << "\n";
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

bool callRootServer(const std::string &domain, uint16_t queryId, std::string &ipAddress, int &hops)
{
    hops++;
    size_t rootServerIndex = std::rand() % rootDnsServers().size();
    // Log the root server being queried and the domain in red color for visibility
    std::cout << "\033[1;31m"; // Set text color to red
    std::cout << "Querying root DNS server: " << rootDnsServers()[rootServerIndex] << " for domain: " << domain << "with rootServerIndex: " << rootServerIndex << "\n";
    std::cout << "\033[0m"; // Reset text color to default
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
    printAllAnswers(answers, response);
    if (isRequiredAnswerRecordPresent(answers, ipAddress, domain))
    {
        std::cout << "Required answer record is for domain " << domain << " present in the answers.\n";
        return true;
    }
    std::cout << "Required answer record is NOT present in the answers.\n";
    if (ntohs(currentDNSHeader.nscount) == 0 && ntohs(currentDNSHeader.aacount) == 0)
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
        std::string nextServer = getNextServerFromAnswers(answers, response, prevServer);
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
            if (!callRootServer(nextServer, static_cast<uint16_t>(std::rand()), nextServerAddress, hops))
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
        if (callCustomServer(nextServerAddress, domain, ipAddress, hops))
        {
            return true;
        }
        prevServer = nextServer;
    }

    return false;
}

static std::mutex g_dnsMutex;

// Wraps existing recursive DNS resolution logic and returns a JSON string
std::string runRecursiveResolver(const std::string &domain)
{
    std::lock_guard<std::mutex> lock(g_dnsMutex);
    const uint16_t queryId = static_cast<uint16_t>(std::rand());
    std::string ipAddress;
    int hops = 0;

    if (callRootServer(domain, queryId, ipAddress, hops))
    {
        return R"({"domain": ")" + domain + R"(", "ip": ")" + ipAddress + R"(", "hops": )" + std::to_string(hops) + R"(, "status": "success"})";
    }
    return R"({"domain": ")" + domain + R"(", "error": "Resolution failed", "status": "error"})";
}

int main()
{
    srand(static_cast<unsigned int>(time(nullptr))); // Seed the random number generator

    httplib::Server svr;

    // Allow your frontend (e.g., GitHub Pages / localhost) to call this API
    svr.set_default_headers({
        {"Access-Control-Allow-Origin", "*"}
    });

    // Listen for GET requests at /resolve?domain=example.com
    svr.Get("/resolve", [](const httplib::Request &req, httplib::Response &res) {
        if (!req.has_param("domain")) {
            res.status = 400;
            res.set_content(R"({"error": "Missing domain parameter"})", "application/json");
            return;
        }

        std::string domain = req.get_param_value("domain");
        std::string jsonResult = runRecursiveResolver(domain);

        res.set_content(jsonResult, "application/json");
    });

    // Read PORT from cloud environment (Render/Cloud Run) or default to 8080
    const char *portEnv = std::getenv("PORT");
    int port = portEnv ? std::stoi(portEnv) : 8080;

    std::cout << "Listening for HTTP requests on 0.0.0.0:" << port << "...\n";

    // Bind to 0.0.0.0 (required for Docker/cloud hosting)
    svr.listen("0.0.0.0", port);
    return 0;
}
