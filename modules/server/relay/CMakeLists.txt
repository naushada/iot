cmake_minimum_required(VERSION 3.16.3)
project(server_relay CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The logic of iot-relayd (esp32/docs/21-remote-ui-relay-spec.md), free of
# sockets and of ACE so it is tested on its own.
find_package(OpenSSL REQUIRED)

add_library(server_relay STATIC
    src/frame.cc
    src/http.cc
    src/hub.cc
    src/sessions.cc
    src/wanted.cc
    src/websocket.cc)
target_include_directories(server_relay
    PUBLIC inc
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../apps/3rdparty/json/single_include)
target_link_libraries(server_relay PUBLIC OpenSSL::Crypto)

# The daemon needs ACE and the data-store client, so it is built only on
# request, as the cloud image does.
option(BUILD_RELAY_DAEMON "Build iot-relayd" OFF)
if(BUILD_RELAY_DAEMON)
    if(NOT DEFINED ACE_ROOT)
        set(ACE_ROOT /usr/local/ACE_TAO-7.0.0)
    endif()
    if(NOT TARGET datastore_client)
        add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../data-store
                         ${CMAKE_BINARY_DIR}/data-store EXCLUDE_FROM_ALL)
    endif()
    add_executable(iot-relayd daemon/main.cc daemon/server.cc)
    target_include_directories(iot-relayd PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../../data-store/inc ${ACE_ROOT}/include)
    target_link_directories(iot-relayd PRIVATE ${ACE_ROOT}/lib)
    target_link_libraries(iot-relayd
        server_relay datastore_client ACE pthread)
endif()

option(BUILD_SERVER_RELAY_TESTS "Build server/relay gtest suite" OFF)
if(BUILD_SERVER_RELAY_TESTS)
    find_package(GTest REQUIRED)
    enable_testing()
    add_executable(relay-tests test/relay_test.cc test/hub_test.cc)
    target_link_libraries(relay-tests
        server_relay GTest::gtest_main GTest::gtest pthread)
    add_test(NAME relay-tests COMMAND relay-tests)
endif()
