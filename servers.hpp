#pragma once

#include <string>
#include <vector>

// Returns the bootstrap servers used to start iterative DNS resolution.
const std::vector<std::string> &rootDnsServers();
