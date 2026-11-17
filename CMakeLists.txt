cmake_minimum_required(VERSION 3.10)

project(main)

add_executable(main
    main.cpp
    API.cpp
    parser.cpp
    query.cpp
    servers.cpp
)

add_executable(client client.cpp)

target_link_libraries(client PRIVATE ws2_32)
target_link_libraries(main PRIVATE ws2_32)