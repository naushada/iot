# ESP-IDF project for the device firmware (docs/12-m3-bringup.md). Built by
# esp32/build.sh esp32 <chip> in the espressif/idf container; nothing compiles on
# the host. The source tree is laid out as in the repo: /src/esp32 and /src/apps.
cmake_minimum_required(VERSION 3.16)
set(EXTRA_COMPONENT_DIRS ${CMAKE_CURRENT_LIST_DIR}/components)
if(DEFINED ENV{IOT_BUILD_ID})
  set(PROJECT_VER "$ENV{IOT_BUILD_ID}")  # At most 31 characters.
endif()
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(iot_esp32)

# The UI, gzip-compressed by build.sh into $WWW_DIR (or an empty folder when the
# UI was not built), is flashed into the "www" partition.
if(DEFINED ENV{WWW_DIR})
  spiffs_create_partition_image(www $ENV{WWW_DIR} FLASH_IN_PROJECT)
endif()
