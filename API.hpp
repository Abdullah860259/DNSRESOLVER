#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Sends one DNS packet and returns the raw UDP response.
bool queryDnsServer(const std::string &serverAddress,
                    const std::vector<uint8_t> &request,
                    std::vector<uint8_t> &response,
                    uint16_t port = 53);
