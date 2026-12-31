# Copyright (c) 2026 Telink Semiconductor
# SPDX-License-Identifier: Apache-2.0
#
# Auto-detect the Telink Secure Bootloader (SBOOT) firmware and reserve the
# 20 KB (0x5000) it occupies before MCUboot when it is present.
#
# Include this file from a board's pre_dt_board.cmake so it runs before
# Kconfig. SOC_DIR / SOC_NAME / SOC_SERIES are not available at this stage
# because they are derived from CONFIG_SOC after Kconfig, so the chip is
# reverse-derived from the board directory name instead.

# BOARD_DIR is the vendor board directory, e.g. <zephyr>/boards/telink/tl3238x.
get_filename_component(_telink_board_name "${BOARD_DIR}" NAME)
string(TOLOWER "${_telink_board_name}" _telink_board_lower)
string(TOUPPER "${_telink_board_lower}" _telink_soc_upper)

# The shared SOC series directory is named telink_tl5x while its only SOC is
# telink_tl5238x (TL523X). Map it explicitly so the firmware directory is not
# assembled as a bogus TL5X_FW path.
if("${_telink_soc_upper}" STREQUAL "TL5X")
  set(_telink_soc_upper "TL523X")
endif()

if(NOT DEFINED TELINK_SOC_FW_DIR)
  set(TELINK_SOC_FW_DIR "${_telink_soc_upper}_FW")
endif()
set(TELINK_SBOOT_DIR "${TELINK_SOC_FW_DIR}")
set(TELINK_SBOOT_FILE
    "${ZEPHYR_BASE}/${TELINK_SBOOT_DIR}/SBOOT/Secure_Bootloader.bin")

# Opt-in on purpose: reserving the 0x5000 window changes where MCUboot is
# linked, which only works for projects whose boot layout leaves 20 KB for the
# SBOOT. Auto-detecting the vendor firmware file made the layout depend on
# whether an untracked TL323X_FW/ directory happened to exist in the tree, and
# broke e.g. Matter's 2 MB partitions (boot_partition = 0x15000 leaves 64 KB
# for MCUboot). Enable with -DTELINK_SBOOT=ON, or set TELINK_SBOOT before
# including this file from a board.
# Two ways to enable it:
#   - single-image build:  -DTELINK_SBOOT=ON
#   - sysbuild (MCUboot):  TELINK_SBOOT=ON west build ...
# sysbuild forwards -D only to the top-level project, so the bootloader image
# would keep seeing the default; the environment variable is inherited by every
# image and therefore works there too.
set(_telink_sboot_default OFF)
if(DEFINED ENV{TELINK_SBOOT})
  string(TOUPPER "$ENV{TELINK_SBOOT}" _telink_sboot_env)
  if(_telink_sboot_env MATCHES "^(ON|TRUE|YES|Y|1)$")
    set(_telink_sboot_default ON)
  endif()
endif()
option(TELINK_SBOOT "Reserve 0x5000 for the Telink SBOOT firmware" ${_telink_sboot_default})

if(NOT TELINK_SBOOT)
  message(STATUS "Telink SBOOT disabled (CONFIG_MCUBOOT_START_OFFSET=0x0); "
                 "pass -DTELINK_SBOOT=ON to reserve the 0x5000 window")
elseif(EXISTS "${TELINK_SBOOT_FILE}")
  file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/misc")
  set(TELINK_SBOOT_CONF "${CMAKE_BINARY_DIR}/misc/telink_sboot.conf")
  file(WRITE "${TELINK_SBOOT_CONF}" "CONFIG_MCUBOOT_START_OFFSET=0x5000\n")
  list(APPEND EXTRA_CONF_FILE "${TELINK_SBOOT_CONF}")
  message(STATUS "Telink SBOOT enabled: ${TELINK_SBOOT_FILE} "
                 "(CONFIG_MCUBOOT_START_OFFSET=0x5000)")
else()
  message(WARNING "TELINK_SBOOT=ON but ${TELINK_SBOOT_FILE} was not found; "
                  "keeping CONFIG_MCUBOOT_START_OFFSET=0x0")
endif()
