#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct DnsAnswer
{
    std::string address;
    uint32_t ttl;
};

// Parses the response's A records and rejects malformed or unrelated packets.
size_t parseDnsResponse(const std::vector<uint8_t> &response,
                      uint16_t expectedQueryId,
                      std::vector<DnsAnswer> &answers);
