# Copyright (c) 2025-2026 Telink
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(ot_cli)

target_sources(app PRIVATE src/main.c)
target_sources(app PRIVATE src/le_task.c)
if(CONFIG_BT_TLX_CHANNEL_SOUNDING)
    target_sources(app PRIVATE src/cs_reflector.c)
endif()

if(CONFIG_ZIGBEE_ENABLE)
    # Zigbee sampleLight application layer (same sources as
    # apps/tl721x_zigbee_light). It is built as its own library instead of
    # being compiled into the application target, because the Zigbee SDK and
    # the BLE SDK source tree ship same-named headers (tl_common.h,
    # platform.h, bit.h, ...). Adding the Zigbee include directories to the
    # application target shadows the BLE SDK headers used by src/le_task.c
    # when the controller is built from source (CONFIG_COMPILE_SDK=n).
    zephyr_library()
    target_link_libraries(app PRIVATE ${ZEPHYR_CURRENT_LIBRARY})
    zephyr_library_sources(
        src/zb_light.c
        src/zb_callbacks.c
        src/zb_light_cfg.c
    )

    target_include_directories(${ZEPHYR_CURRENT_LIBRARY} BEFORE PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    if(TARGET zigbee_sdk)
        target_compile_definitions(zigbee_sdk INTERFACE ZB_ROUTER_ROLE=1)
        zephyr_library_link_libraries(zigbee_sdk)

        get_target_property(ZIGBEE_SDK_INCLUDE_DIRS zigbee_sdk INTERFACE_INCLUDE_DIRECTORIES)
        target_include_directories(${ZEPHYR_CURRENT_LIBRARY} BEFORE PRIVATE
            ${ZIGBEE_SDK_INCLUDE_DIRS}
        )
    endif()
endif()
