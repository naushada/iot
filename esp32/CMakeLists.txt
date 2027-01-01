cmake_minimum_required(VERSION 3.20)
project(iot_esp32 CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

set(APPS ${CMAKE_CURRENT_SOURCE_DIR}/../apps)
set(RELAY ${CMAKE_CURRENT_SOURCE_DIR}/../modules/server/relay)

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
    core/app/device_runner.cc
    core/app/runner_config.cc
    core/config/config_service.cc
    core/config/http_settings.cc
    core/config/radio_settings.cc
    core/config/lua_file.cc
    core/config/users.cc
    core/protocol/line.cc
    core/protocol/line_queue.cc
    core/protocol/server.cc
    core/store/data_store.cc
    core/store/log.cc
    core/store/stats.cc
    web/api.cc
    web/core_link.cc
    core/compat/coap_adapter.cc
    core/lwm2m/device_client.cc
    core/net/firewall.cc
    core/net/firewall_service.cc
    core/lwm2m/identity.cc
    core/lwm2m/relay.cc
    core/mdns/dns_message.cc
    core/mdns/responder.cc
    core/net/mbedtls_channel.cc
    core/net/routing_view.cc
    core/net/uplink.cc
    core/net/websocket_client.cc
    core/ota/cloud_update.cc
    core/ota/update_package.cc
    core/ota/update_service.cc
    core/storage/storage.cc
    ${SHARED_SOURCES})
target_include_directories(core PUBLIC
    core/storage
    core/app core/compat core/config core/lwm2m core/mdns core/net
    core/ota core/protocol
    core/store hal web
    ${APPS}/inc ${APPS}/3rdparty/json/single_include)
target_compile_options(core PUBLIC
    -Wall -Wextra -include ${CMAKE_CURRENT_SOURCE_DIR}/core/compat/compat.h)
find_library(MBEDTLS mbedtls REQUIRED)
find_library(MBEDX509 mbedx509 REQUIRED)
find_library(MBEDCRYPTO mbedcrypto REQUIRED)
target_link_libraries(core PUBLIC ${MBEDTLS} ${MBEDX509} ${MBEDCRYPTO})

find_package(Lua 5.4 REQUIRED)
find_package(Threads REQUIRED)
target_include_directories(core PUBLIC ${LUA_INCLUDE_DIR})
target_link_libraries(core PUBLIC ${LUA_LIBRARIES} Threads::Threads)

add_executable(esp32-core
    ports/linux/core_main.cc ports/linux/line_pipe.cc ports/posix/udp_socket.cc
    ports/posix/tls_server.cc)
add_executable(esp32-web
    ports/linux/web_main.cc ports/linux/line_pipe.cc ports/posix/http_server.cc
    ports/posix/mdns_server.cc ports/posix/tls_server.cc)
foreach(program esp32-core esp32-web)
  target_include_directories(${program} PRIVATE ports/linux ports/posix)
  target_link_libraries(${program} PRIVATE core)
endforeach()

enable_testing()
find_package(GTest REQUIRED)
# The server halves are test doubles for the cloud.
add_executable(core_test
    test/config_test.cc
    test/core_test.cc
    test/data_store_test.cc
    test/firewall_test.cc
    test/https_test.cc
    test/line_queue_test.cc
    test/mdns_test.cc
    test/ota_test.cc
    test/radio_settings_test.cc
    test/routing_view_test.cc
    test/stats_test.cc
    test/storage_test.cc
    test/ui_access_test.cc
    test/uplink_test.cc
    test/web_test.cc
    test/relay_client_test.cc
    # The cloud's own framing stands in for iot-relayd.
    ${RELAY}/src/websocket.cc
    ${RELAY}/src/frame.cc
    ports/posix/relay_bridge.cc
    ports/posix/relay_client.cc
    ${APPS}/src/lwm2m_bootstrap_server.cpp
    ${APPS}/src/lwm2m_registration_server.cpp
    ports/posix/http_server.cc
    ports/posix/tls_server.cc)
target_include_directories(core_test PRIVATE ports/posix ${RELAY}/inc)
find_library(CRYPTO crypto REQUIRED)
target_link_libraries(core_test PRIVATE core ${CRYPTO} GTest::gtest_main)
target_compile_definitions(core_test PRIVATE
    SCHEMA_PATH="${CMAKE_CURRENT_SOURCE_DIR}/config/schema.lua"
    RELEASED_SCHEMA_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/released_schema.lua")
add_test(NAME core_test COMMAND core_test)
