# Copyright (c) 2026 Telink Semiconductor
# SPDX-License-Identifier: Apache-2.0

if(NOT DEFINED TELINK_SOC_FW_DIR)
  set(TELINK_SOC_FW_DIR "TL323X_FW")
endif()
include(${ZEPHYR_BASE}/boards/common/telink_sboot.cmake)
