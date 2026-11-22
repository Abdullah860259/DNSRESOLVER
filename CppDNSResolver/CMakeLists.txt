cmake_minimum_required(VERSION 3.10)

project(dns-resolver)

# ── Public headers visible to all targets ──
include_directories(${PROJECT_SOURCE_DIR}/include)

# ── DNS resolver library (static) ──
add_library(dns_lib STATIC
    src/api.cpp
    src/parser.cpp
    src/query.cpp
    src/servers.cpp
)
target_link_libraries(dns_lib PRIVATE ws2_32)

# ── Main resolver executable ──
add_executable(dns_resolver src/main.cpp)
target_link_libraries(dns_resolver PRIVATE dns_lib ws2_32 crypt32)

# ── Client test executable ──
add_executable(client apps/client.cpp)
target_link_libraries(client PRIVATE ws2_32)
