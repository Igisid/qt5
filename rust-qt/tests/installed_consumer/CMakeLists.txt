cmake_minimum_required(VERSION 3.16)
project(QTRustInstalledConsumer LANGUAGES CXX)

find_package(QTRustCore CONFIG REQUIRED)

# The same consumer sources are built against either distribution format.
# An executable must select exactly one of them (never both).
set(QTRustCore_TARGET "QTRust::CoreShared" CACHE STRING
    "Installed QTRustCore target used by this consumer")
set_property(CACHE QTRustCore_TARGET PROPERTY STRINGS
    QTRust::CoreShared QTRust::CoreStatic QTRust::Core)

add_executable(consumer_one
    consumer_one.cpp
    consumer_common.cpp
    consumer_peer.cpp
)
target_link_libraries(consumer_one PRIVATE ${QTRustCore_TARGET})

add_executable(consumer_two
    consumer_two.cpp
    consumer_common.cpp
    consumer_peer.cpp
)
target_link_libraries(consumer_two PRIVATE ${QTRustCore_TARGET})
