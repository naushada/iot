# One component holds the firmware: the portable core and web code, the shared
# LwM2M sources from apps/, the POSIX socket and HTTP code, and the ESP32 glue.
set(ESP32_DIR ${CMAKE_CURRENT_LIST_DIR}/../../..)
set(APPS_DIR ${ESP32_DIR}/../apps)

set(SHARED_SOURCES
    ${APPS_DIR}/src/lwm2m_bootstrap_client.cpp
    ${APPS_DIR}/src/lwm2m_codec_linkformat.cpp
    ${APPS_DIR}/src/lwm2m_codec_plaintext.cpp
    ${APPS_DIR}/src/lwm2m_codec_registry.cpp
    ${APPS_DIR}/src/lwm2m_codec_senml.cpp
    ${APPS_DIR}/src/lwm2m_codec_tlv.cpp
    ${APPS_DIR}/src/lwm2m_dm_client.cpp
    ${APPS_DIR}/src/lwm2m_object_store.cpp
    ${APPS_DIR}/src/lwm2m_observe.cpp
    ${APPS_DIR}/src/lwm2m_registration.cpp
    ${APPS_DIR}/src/lwm2m_registration_client.cpp)

# HTTPS needs the PSRAM of the ESP32-S3 (docs/16-https.md).
set(TLS_SOURCES)
if(IDF_TARGET STREQUAL "esp32s3")
    set(TLS_SOURCES ${ESP32_DIR}/ports/posix/tls_server.cc ota_target.cc
        relay_tls.cc http_source.cc storage_reader.cc)
endif()

idf_component_register(
    SRCS
        main.cc netif_uplink.cc wifi.cc
        ${ESP32_DIR}/core/app/device_runner.cc
        ${ESP32_DIR}/core/app/runner_config.cc
        ${ESP32_DIR}/core/config/config_service.cc
        ${ESP32_DIR}/core/config/http_settings.cc
        ${ESP32_DIR}/core/config/radio_settings.cc
        ${ESP32_DIR}/core/ota/cloud_update.cc
        ${ESP32_DIR}/core/ota/update_package.cc
        ${ESP32_DIR}/core/ota/update_service.cc
        ${ESP32_DIR}/core/storage/storage.cc
        ${ESP32_DIR}/core/config/lua_file.cc
        ${ESP32_DIR}/core/config/users.cc
        ${ESP32_DIR}/core/protocol/line.cc
        ${ESP32_DIR}/core/protocol/line_queue.cc
        ${ESP32_DIR}/core/protocol/server.cc
        ${ESP32_DIR}/core/store/data_store.cc
        ${ESP32_DIR}/core/store/log.cc
        ${ESP32_DIR}/core/store/stats.cc
        ${ESP32_DIR}/core/compat/coap_adapter.cc
        ${ESP32_DIR}/core/lwm2m/device_client.cc
        ${ESP32_DIR}/core/lwm2m/relay.cc
        ${ESP32_DIR}/core/lwm2m/identity.cc
        ${ESP32_DIR}/core/mdns/dns_message.cc
        ${ESP32_DIR}/core/mdns/responder.cc
        ${ESP32_DIR}/ports/posix/mdns_server.cc
        ${ESP32_DIR}/core/net/firewall.cc
        ${ESP32_DIR}/core/net/firewall_service.cc
        ${ESP32_DIR}/core/net/mbedtls_channel.cc
        ${ESP32_DIR}/core/net/websocket_client.cc
        ${ESP32_DIR}/ports/posix/relay_bridge.cc
        ${ESP32_DIR}/ports/posix/relay_client.cc
        ${ESP32_DIR}/core/net/routing_view.cc
        ${ESP32_DIR}/core/net/uplink.cc
        ${ESP32_DIR}/web/api.cc
        ${ESP32_DIR}/web/core_link.cc
        ${ESP32_DIR}/ports/posix/http_server.cc
        ${ESP32_DIR}/ports/posix/udp_socket.cc
        lwip_hook.cc
        router.cc
        ${SHARED_SOURCES}
        ${TLS_SOURCES}
    INCLUDE_DIRS
        .
        ${ESP32_DIR}/core/app ${ESP32_DIR}/core/compat ${ESP32_DIR}/core/config
        ${ESP32_DIR}/core/lwm2m ${ESP32_DIR}/core/mdns ${ESP32_DIR}/core/net
        ${ESP32_DIR}/core/protocol ${ESP32_DIR}/core/ota
        ${ESP32_DIR}/core/storage
        ${ESP32_DIR}/core/store ${ESP32_DIR}/hal ${ESP32_DIR}/web
        ${ESP32_DIR}/ports/posix
        ${APPS_DIR}/inc ${APPS_DIR}/3rdparty/json/single_include
    REQUIRES
        lua mbedtls esp-tls esp_http_client esp_wifi esp_netif esp_event nvs_flash spiffs lwip
        esp_system esp_app_format app_update esp_partition pthread heap
        bootloader_support spi_flash)

# The shared LwM2M sources include "coap_adapter.hpp" and "dtls_adapter.hpp";
# compat.h stands in for both (core/compat/compat.h).
target_compile_options(${COMPONENT_LIB} PRIVATE
    -include ${ESP32_DIR}/core/compat/compat.h)

# The firewall hook (lwip_hooks.h) is compiled into lwIP itself: ESP-IDF's
# documented way to add a hook is to name a header to include. lwIP needs the
# directory on its include path and the name as a definition.
idf_component_get_property(lwip_lib lwip COMPONENT_LIB)
target_include_directories(${lwip_lib} PRIVATE ${CMAKE_CURRENT_LIST_DIR})
target_compile_definitions(${lwip_lib} PRIVATE
    "ESP_IDF_LWIP_HOOK_FILENAME=\"lwip_hooks.h\"")
