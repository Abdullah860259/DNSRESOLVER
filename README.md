# DNS Resolver

DNS Resolver is a full-stack DNS lookup application. Its C++ backend performs iterative DNS resolution from the root servers, while a React interface displays the result and the path taken through the DNS hierarchy. An Express proxy applies rate limiting and caches successful lookups in Redis. Caddy serves the frontend and routes API traffic to the proxy.

## Architecture

```mermaid
flowchart LR
    Browser[Browser]
    subgraph Compose[Docker Compose]
        Caddy[Caddy<br/>frontend service]
        React[React + Vite<br/>static frontend]
        Proxy[Express proxy<br/>port 3000]
        Redis[(Redis<br/>cache + rate limits)]
        Cpp[C++ DNS resolver<br/>HTTP port 8080]
    end
    DNS[Root, TLD, and<br/>authoritative DNS servers]

    Browser -->|Page request| Caddy
    Caddy -->|Static assets| React
    Browser -->|GET /resolve?domain=...| Caddy
    Caddy -->|/resolve and /health| Proxy
    Proxy -->|Check cache / rate limit| Redis
    Proxy -->|Cache miss: resolve domain| Cpp
    Cpp -->|Iterative DNS queries over UDP/53| DNS
    DNS -->|Answers and referrals| Cpp
    Cpp -->|Resolution result| Proxy
    Proxy -->|Cache IP for 1 hour| Redis
    Proxy -->|JSON response| Caddy
    Caddy -->|JSON response| Browser
```

### Request lifecycle

1. Caddy serves the compiled React application. It also forwards `/resolve` and `/health` requests to the Express proxy.
2. The browser sends a domain lookup to `/resolve?domain=...`. The frontend validates the name and keeps up to 50 lookup records in browser `localStorage`.
3. The proxy applies a per-client rate limit of 10 requests per 60 seconds. It checks Redis for a cached IPv4 result for the domain.
4. On a cache hit, the proxy returns the cached address. On a miss, it calls the C++ HTTP API.
5. The C++ resolver sends non-recursive DNS queries over UDP, follows referrals from a root server through TLD and authoritative servers, and resolves missing nameserver addresses when glue records are unavailable. It follows CNAMEs and returns the resolved address and hop trace.
6. The proxy caches the returned IP in Redis for one hour and sends the JSON response to the browser.

Redis is also used for rate-limit counters. Its data is persisted in the `redis-data` Docker volume, and Redis is configured with a 128 MB max-memory limit and an all-keys LRU eviction policy. The frontend and Caddy are packaged together in the `frontend` service; Caddy is not a separate Compose service.

## Services

| Service | Technology | Responsibility |
| --- | --- | --- |
| `frontend` | React, TypeScript, Vite, Caddy | Builds and serves the web UI; routes API and health requests to the proxy. |
| `proxy` | Node.js, Express, TypeScript | Exposes the public API, logs requests, enforces rate limits, and reads/writes the Redis cache. |
| `cppserver` | C++17, CMake, cpp-httplib | Provides the HTTP endpoint and performs iterative DNS lookups over UDP. |
| `redis` | Redis | Stores lookup cache entries and rate-limit counters. |

Within the Compose network, the proxy reaches the C++ resolver at `http://cppserver:8080` and Redis at `redis:6379`. The C++ service needs outbound network access to DNS servers on UDP port 53.

## Project structure

```text
DNS/
├── .gitignore
├── .vscode/                            # VS Code build and debug configuration
├── README.md
├── docker-compose.yml                 # Base service definitions and Redis volume
├── docker-compose.override.yml        # Localhost ports for development (auto-merged)
├── docker-compose.prod.yml            # Public Caddy ports, domain, and production secrets
├── package.json                       # Root npm manifest
├── package-lock.json
├── CppDNSResolver/
│   ├── .dockerignore
│   ├── CMakeLists.txt                  # C++ library and resolver executable
│   ├── Dockerfile                      # Multi-stage Linux build and runtime
│   ├── apps/
│   │   └── client.cpp                  # Standalone socket connectivity client
│   ├── docs/
│   │   └── Learning.md                 # Development notes
│   ├── include/
│   │   ├── httplib.h                   # Header-only HTTP server
│   │   └── dns/
│   │       ├── api.hpp                 # DNS UDP query interface
│   │       ├── dns_types.hpp           # DNS wire-format and parsed-record types
│   │       ├── parser.hpp              # DNS response and compressed-name parser
│   │       ├── query.hpp               # DNS request builder
│   │       └── servers.hpp             # Root-server list interface
│   └── src/
│       ├── main.cpp                    # HTTP API and iterative resolution flow
│       ├── api.cpp                     # UDP socket send/receive and timeout
│       ├── parser.cpp                  # DNS response parsing
│       ├── query.cpp                   # DNS request packet construction
│       └── servers.cpp                 # IPv4 addresses of the root servers
├── frontend/
│   ├── .dockerignore
│   ├── .gitignore
│   ├── .oxlintrc.json
│   ├── Caddyfile                       # Static file serving and API routing
│   ├── Dockerfile                      # Vite build followed by Caddy runtime
│   ├── README.md
│   ├── index.html
│   ├── package.json
│   ├── package-lock.json
│   ├── tsconfig.app.json
│   ├── tsconfig.json
│   ├── tsconfig.node.json
│   ├── vite.config.ts                  # Local dev proxy to the C++ API
│   ├── public/
│   │   ├── favicon.svg
│   │   └── icons.svg
│   └── src/
│       ├── App.tsx                     # Lookup, demo mode, and history state
│       ├── index.css
│       ├── main.tsx                    # React entry point
│       ├── assets/
│       │   ├── hero.png
│       │   └── vite.svg
│       ├── components/
│       │   ├── common/
│       │   │   ├── CopyButton.tsx
│       │   │   └── Icons.tsx
│       │   └── dashboard/              # Search, results, metrics, and history UI
│       │       ├── ErrorBanner.tsx
│       │       ├── Header.tsx
│       │       ├── HistorySidebar.tsx
│       │       ├── HopTraceTimeline.tsx
│       │       ├── LoadingSkeleton.tsx
│       │       ├── MetricCards.tsx
│       │       ├── RawJsonView.tsx
│       │       ├── ResultSection.tsx
│       │       └── SearchSection.tsx
│       ├── constants/
│       │   └── dns.ts
│       ├── types/
│       │   └── dns.ts
│       └── utils/
│           ├── badges.ts
│           ├── formatters.ts
│           ├── mockData.ts
│           ├── storage.ts
│           └── validation.ts
└── proxy/
    ├── .dockerignore
    ├── Dockerfile                      # TypeScript build and Node.js runtime
    ├── package.json
    ├── package-lock.json
    ├── server.ts                       # Express routes and C++/Redis integration
    ├── tsconfig.json
    ├── middleware/
    │   ├── logger.ts
    │   └── ratelimiter.ts
    ├── redis/
    │   └── redisClient.ts
    └── types/
        └── types.ts
```

Generated build directories, `node_modules`, and local `.env` files are omitted from this tree.

## Run with Docker Compose

Docker Compose is the recommended way to run the complete application. From the repository root:

```bash
docker compose up --build
```

Compose automatically merges `docker-compose.override.yml` for a normal local invocation. The local endpoints are:

| URL | Service |
| --- | --- |
| `http://localhost:5173` | Web application (Caddy) |
| `http://localhost:3000/health` | Proxy health endpoint |
| `http://localhost:3000/resolve?domain=example.com` | Proxy DNS API |
| `http://localhost:8080/resolve?domain=example.com` | C++ DNS API directly |

The local override binds these ports to `127.0.0.1`. Local Compose defaults Redis authentication to `devpassword`; use that default only for local development. To stop the stack, run `docker compose down`. The named Redis volume is retained; add `-v` to `down` only if you intentionally want to remove persisted Redis data.

## Production deployment

The production Compose file publishes Caddy on ports 80 and 443 and configures the domain `dns.abdullahanwar.tech`. Before starting, point that domain to the host and allow inbound HTTP/HTTPS traffic. Create a root-level `.env` file containing a strong Redis password:

```dotenv
REDIS_PASSWORD=replace-with-a-long-random-secret
```

Start the production configuration with:

```bash
docker compose -f docker-compose.yml -f docker-compose.prod.yml up --build -d
```

The production Compose file requires `REDIS_PASSWORD`; it does not fall back to the development password. Do not commit the `.env` file. Caddy data and configuration are stored in the `caddy-data` and `caddy-config` volumes.

## API

### `GET /resolve?domain=<domain>`

Resolves a domain. The proxy returns `cacheHit: true` when it serves an address from Redis and `cacheHit: false` when the request was resolved by the C++ backend. A live result includes the resolution hop trace; cached results contain the domain and IP without a new trace.

Example live response:

```json
{
  "domain": "example.com",
  "ip": "93.184.216.34",
  "hops": 3,
  "status": "success",
  "requests": [
    {
      "hop": 1,
      "domain": "example.com",
      "server_ip": "198.41.0.4",
      "server_type": "root",
      "result": "referral"
    }
  ],
  "cacheHit": false
}
```

The `requests` array above is abbreviated. A cache-hit response has this shape:

```json
{
  "domain": "example.com",
  "ip": "93.184.216.34",
  "status": "success",
  "cacheHit": true
}
```

The proxy returns HTTP 400 if `domain` is missing and HTTP 429 when the rate limit is exceeded. The C++ service also exposes `GET /resolve?domain=<domain>` directly, but requests to it bypass proxy caching and rate limiting.

### `GET /health`

Returns `{"status":"ok"}` from the Express proxy.

## Develop locally

### Frontend

```bash
cd frontend
npm ci
npm run dev
```

Vite starts the UI on its development server (normally `http://localhost:5173`) and proxies `/resolve` directly to `http://localhost:8080`. For this mode, run the C++ service separately. This Vite development route bypasses the Express proxy and Redis; use Docker Compose to exercise the complete production-style request path.

### C++ resolver

Requires CMake 3.10+ and a C++17 compiler. From the repository root:

```bash
cmake -S CppDNSResolver -B CppDNSResolver/build
cmake --build CppDNSResolver/build --config Release
```

Run the resulting `dns_resolver` executable (on Windows, `CppDNSResolver/build/Release/dns_resolver.exe`; on single-configuration generators, it is typically in `CppDNSResolver/build/`). The HTTP API listens on port 8080 by default; set `PORT` to change it.

### Express proxy

Requires Node.js 20+. The proxy expects `REDIS_URL` and `CPPSERVER_URL`; `PORT` defaults to 3000 and `FRONTEND_URL` defaults to `http://localhost:5173`.

```bash
cd proxy
npm ci
npm run build
npm start
```

Start Redis and the C++ service separately, and configure those environment variables for the proxy process. The Compose setup supplies these settings automatically.

## DNS resolver details

- DNS queries request A records and are sent with recursion disabled so the C++ backend follows referrals itself.
- Resolution starts at one of the 13 configured IPv4 root-server addresses, then follows nameserver referrals toward the authoritative servers.
- Glue A records are used when present; otherwise, the resolver looks up the nameserver hostname.
- CNAME records are followed by starting a new lookup for the canonical name.
- DNS names with pointer compression are parsed with bounds and pointer-loop checks.
- Each UDP receive has a five-second timeout. The resolver binds its outgoing UDP socket to local port `55555`, which can be useful for packet capture filtering (`udp.port == 55555`).
- The response parser recognizes A, AAAA, NS, MX, and CNAME records. The resolver's query builder currently requests A records.
