cmake_minimum_required(VERSION 3.16)
project(QTRustInstalledConsumer LANGUAGES CXX)

find_package(QTRustCore CONFIG REQUIRED)

add_executable(consumer_one
    consumer_one.cpp
    consumer_common.cpp
    consumer_peer.cpp
)
target_link_libraries(consumer_one PRIVATE QTRust::Core)

add_executable(consumer_two
    consumer_two.cpp
    consumer_common.cpp
    consumer_peer.cpp
)
target_link_libraries(consumer_two PRIVATE QTRust::Core)
