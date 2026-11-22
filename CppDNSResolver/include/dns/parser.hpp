#pragma once

#include "dns/dns_types.hpp"

#include <cstdint>
#include <string>
#include <vector>

struct DnsAnswer
{
    std::string address;
    uint32_t ttl;
};

bool readDnsName(const std::vector<uint8_t> &packet, size_t &cursor, std::string &out_name);
// Parses the response's A records and rejects malformed or unrelated packets.
size_t parseDnsResponse(const std::vector<uint8_t> &response,
                      uint16_t expectedQueryId,
                      std::vector<DNSAnswerHeader> &answers,
                      DNSHeader &currentDNSHeader);
