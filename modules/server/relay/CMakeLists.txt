cmake_minimum_required(VERSION 3.16.3)
project(server_relay CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The logic of iot-relayd (esp32/docs/21-remote-ui-relay-spec.md), free of
# sockets and of ACE so it is tested on its own.
find_package(OpenSSL REQUIRED)

add_library(server_relay STATIC
    src/frame.cc
    src/sessions.cc
    src/wanted.cc
    src/websocket.cc)
target_include_directories(server_relay
    PUBLIC inc
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../apps/3rdparty/json/single_include)
target_link_libraries(server_relay PUBLIC OpenSSL::Crypto)

option(BUILD_SERVER_RELAY_TESTS "Build server/relay gtest suite" OFF)
if(BUILD_SERVER_RELAY_TESTS)
    find_package(GTest REQUIRED)
    enable_testing()
    add_executable(relay-tests test/relay_test.cc)
    target_link_libraries(relay-tests
        server_relay GTest::gtest_main GTest::gtest pthread)
    add_test(NAME relay-tests COMMAND relay-tests)
endif()
