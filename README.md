# DNS Resolver

A recursive DNS resolver built from scratch in C++ that performs iterative resolution starting from the root DNS servers — no system resolver or third-party DNS library involved.

## How It Works

This resolver mimics what a real recursive DNS server (like `8.8.8.8` or `1.1.1.1`) does internally. Instead of asking a recursive resolver to do the work, it walks the DNS hierarchy itself:

```
User queries: www.abdullahanwar.tech
         │
         ▼
┌─────────────────┐
│   Root Server   │  "I don't know, but .tech is handled by these NS servers"
│  (198.41.0.4)   │
└────────┬────────┘
         │
         ▼
┌─────────────────┐
│   TLD Server    │  "I don't know, but abdullahanwar.tech is handled by these NS servers"
│  (.tech zone)   │
└────────┬────────┘
         │
         ▼
┌─────────────────────────┐
│  Authoritative Server   │  "Here's the A record: 216.198.79.1"
│  (abdullahanwar.tech)   │
└─────────────────────────┘
```

### Resolution Flow

1. **Build a DNS query packet** — Constructs a raw UDP packet with the DNS header, question section, and query type (A record)
2. **Send to a root server** — Picks one of the 13 root DNS servers at random and sends the query with recursion disabled (`RD=0`)
3. **Parse the referral** — The root server responds with NS records pointing to the TLD servers (e.g., `.com`, `.tech`)
4. **Resolve the NS server's IP** — If the response includes glue records (additional section), use those; otherwise, recursively resolve the NS hostname itself
5. **Query the next server** — Send the same domain query to the referred NS server
6. **Repeat until authoritative** — Keep following referrals down the hierarchy until a server responds with the actual answer (A/AAAA record)
7. **Handle CNAME chains** — If a CNAME is encountered, restart resolution for the canonical name

## Supported Record Types

| Type | Code | Description |
|------|------|-------------|
| A    | 1    | IPv4 address |
| NS   | 2    | Name server |
| CNAME| 5    | Canonical name (alias) |
| SOA  | 6    | Start of authority |
| MX   | 15   | Mail exchange |
| AAAA | 28   | IPv6 address |

## Project Structure

```
DNS/
├── CMakeLists.txt                # Build config — static lib + two executables
│
├── include/                      # Public headers
│   ├── httplib.h                 # Header-only C++ HTTP/HTTPS server library
│   └── dns/
│       ├── dns_types.hpp         # Wire-format structs (DNSHeader, DNSAnswerHeader, etc.)
│       ├── api.hpp               # UDP socket layer — send query, receive response
│       ├── parser.hpp            # Response parser — name decompression, record extraction
│       ├── query.hpp             # Query builder — domain encoding, packet construction
│       └── servers.hpp           # Root server list (13 root DNS server IPs)
│
├── src/                          # Implementation
│   ├── main.cpp                  # Entry point + iterative resolution engine
│   ├── api.cpp                   # Winsock UDP send/receive with timeout
│   ├── parser.cpp                # DNS name decompression + response parsing
│   ├── query.cpp                 # DNS query packet construction
│   └── servers.cpp               # Root DNS server IP addresses
│
├── apps/                         # Standalone tools
│   └── client.cpp                # Simple Winsock connectivity test
│
├── docs/                         # Documentation
│   └── Learning.md               # Development notes and learnings
│
└── build/                        # Build output (gitignored)
```

### Module Responsibilities

```
main.cpp ──► Orchestrates the full iterative resolution
    │
    ├──► query.hpp/cpp    — Encodes domain names into DNS wire format,
    │                       builds the 12-byte header + question section
    │
    ├──► api.hpp/cpp      — Opens a UDP socket (port 55555 for Wireshark),
    │                       sends the raw packet, waits with 5s timeout
    │
    ├──► parser.hpp/cpp   — Reads DNS names with pointer compression,
    │                       extracts all answer/authority/additional records
    │
    ├──► servers.hpp/cpp  — Provides the 13 root server IPs (a–m.root-servers.net)
    │
    └──► dns_types.hpp    — Packed structs matching the DNS wire format:
                            DNSHeader, DNSQFooter, DNSRecordFixedHeader,
                            DNSAnswerHeader
```

## Building

### Prerequisites

- **Windows** with Winsock2 (`ws2_32`)
- **g++** (MSYS2 UCRT64 recommended) or any C++17 compiler
- **CMake** 3.10+

### Build with g++ (direct)

```bash
g++ -std=c++17 -g -Iinclude src/main.cpp src/api.cpp src/parser.cpp src/query.cpp src/servers.cpp -o build/dns_resolver.exe -lws2_32 -lcrypt32
```

### Build with CMake

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

### VS Code

Press `Ctrl+Shift+B` — the default build task compiles the resolver with g++.

## Running

```bash
./build/dns_resolver.exe
```

The server listens on `0.0.0.0:8080` (or the port specified by the `PORT` environment variable) and exposes the `/resolve` endpoint:

```bash
# Example query:
curl "http://localhost:8080/resolve?domain=google.com"
```

Response:
```json
{
  "domain": "google.com",
  "ip": "142.250.75.110",
  "hops": 3,
  "status": "success",
  "requests": [
    {
      "hop": 1,
      "domain": "google.com",
      "server_ip": "198.41.0.4",
      "server_type": "root",
      "result": "referral"
    },
    {
      "hop": 2,
      "domain": "google.com",
      "server_ip": "192.5.6.30",
      "server_type": "authoritative",
      "result": "referral"
    },
    {
      "hop": 3,
      "domain": "google.com",
      "server_ip": "216.239.32.10",
      "server_type": "authoritative",
      "result": "answered"
    }
  ]
}
```

## Key Implementation Details

- **No recursion flag** — Queries are sent with `RD=0`, forcing the resolver to handle iteration itself
- **Pointer compression** — The parser handles DNS name compression (RFC 1035 §4.1.4) with loop detection
- **Glue records** — When a referral includes A records in the additional section, those are used directly to avoid extra lookups
- **NS resolution fallback** — If glue records are missing, the resolver recursively resolves the NS hostname via the root servers
- **CNAME following** — When a CNAME is encountered for the queried domain, the resolver restarts resolution for the canonical name
- **Wireshark-friendly** — Binds to local port 55555 for easy packet capture filtering (`udp.port == 55555`)
- **Timeout handling** — Each UDP query has a 5-second receive timeout to prevent hanging on unreachable servers
