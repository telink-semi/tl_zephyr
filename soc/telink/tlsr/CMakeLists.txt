# Copyright (c) 2024-2026 Telink Semiconductor
# SPDX-License-Identifier: Apache-2.0

# eFuse unique ID helper shared with the TLX family. Both family
# CMakeLists.txt add it, but a build only compiles one SoC family.
zephyr_sources(${CMAKE_CURRENT_LIST_DIR}/../common/telink_unique_id.c)
zephyr_include_directories(${CMAKE_CURRENT_LIST_DIR}/../common)

add_subdirectory(${SOC_SERIES})
add_subdirectory(common)
