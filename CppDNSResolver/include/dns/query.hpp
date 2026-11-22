#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Builds an A/IN DNS query. Recursion is disabled for root-server queries.
std::vector<uint8_t> buildDnsQuery(const std::string &domain,
                                   uint16_t queryId,
                                   bool recursionDesired = false);
