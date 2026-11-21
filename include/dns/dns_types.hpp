#pragma once

#include <cstdint>
#include <string>
#include <vector>


// DNS uses fixed-width fields in network byte order on the wire.
#pragma pack(push, 1)
struct DNSHeader
{
    uint16_t id;
    uint16_t flags;
    uint16_t qncount;
    uint16_t ancount;
    uint16_t nscount;
    uint16_t aacount;
};

struct DNSQFooter
{
    uint16_t qtype;
    uint16_t qclass;
};

struct DNSRecordFixedHeader
{
    uint16_t type;
    uint16_t dnsClass;
    uint32_t ttl;
    uint16_t rdlength;
};
struct DNSAnswerHeader
{
    std::string name;
    uint16_t type;     // Record type, such as A (1) or NS (2).
    uint16_t dnsClass; // Network class, usually IN (1).
    uint32_t ttl;      // How long the record may be cached, in seconds.
    uint16_t rdlength; // Number of bytes in the record data.
    std::vector<uint8_t> rdata; // The record data, such as an IPv4 address.
    size_t rdataOffset = 0;
};
#pragma pack(pop)
