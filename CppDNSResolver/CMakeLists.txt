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

if(WIN32)
    target_link_libraries(dns_lib PUBLIC ws2_32 crypt32)
else()
    find_package(Threads REQUIRED)
    target_link_libraries(dns_lib PUBLIC Threads::Threads)
endif()

# ── Main resolver executable ──
add_executable(dns_resolver src/main.cpp)
target_link_libraries(dns_resolver PRIVATE dns_lib)