cmake_minimum_required(VERSION 3.20)
project(iot_esp32 CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

set(APPS ${CMAKE_CURRENT_SOURCE_DIR}/../apps)

# Shared with the Linux device and cloud builds, compiled from where they live.
set(SHARED_SOURCES
    ${APPS}/src/lwm2m_bootstrap_client.cpp
    ${APPS}/src/lwm2m_codec_linkformat.cpp
    ${APPS}/src/lwm2m_codec_plaintext.cpp
    ${APPS}/src/lwm2m_codec_registry.cpp
    ${APPS}/src/lwm2m_codec_senml.cpp
    ${APPS}/src/lwm2m_codec_tlv.cpp
    ${APPS}/src/lwm2m_dm_client.cpp
    ${APPS}/src/lwm2m_object_store.cpp
    ${APPS}/src/lwm2m_observe.cpp
    ${APPS}/src/lwm2m_registration.cpp
    ${APPS}/src/lwm2m_registration_client.cpp)

add_library(core STATIC
    core/compat/coap_adapter.cc
    core/lwm2m/device_client.cc
    core/lwm2m/identity.cc
    core/net/mbedtls_channel.cc
    ${SHARED_SOURCES})
target_include_directories(core PUBLIC
    core/compat core/lwm2m core/net hal
    ${APPS}/inc ${APPS}/3rdparty/json/single_include)
target_compile_options(core PUBLIC
    -Wall -Wextra -include ${CMAKE_CURRENT_SOURCE_DIR}/core/compat/compat.h)
find_library(MBEDTLS mbedtls REQUIRED)
find_library(MBEDX509 mbedx509 REQUIRED)
find_library(MBEDCRYPTO mbedcrypto REQUIRED)
target_link_libraries(core PUBLIC ${MBEDTLS} ${MBEDX509} ${MBEDCRYPTO})

add_executable(esp32-node ports/linux/main.cc ports/linux/udp_socket.cc)
target_include_directories(esp32-node PRIVATE ports/linux)
target_link_libraries(esp32-node PRIVATE core)

enable_testing()
find_package(GTest REQUIRED)
# The server halves are test doubles for the cloud.
add_executable(core_test
    test/core_test.cc
    ${APPS}/src/lwm2m_bootstrap_server.cpp
    ${APPS}/src/lwm2m_registration_server.cpp)
target_link_libraries(core_test PRIVATE core GTest::gtest_main)
add_test(NAME core_test COMMAND core_test)
