# Copyright (c) 2026 Telink Semiconductor
# SPDX-License-Identifier: Apache-2.0

# The directory name is tl3238x, but the SBOOT firmware directory is the
# series-level TL323X_FW. Set it explicitly so the auto-derivation does not
# look for a non-existent TL3238X_FW and silently drop the 0x5000 offset.
if(NOT DEFINED TELINK_SOC_FW_DIR)
  set(TELINK_SOC_FW_DIR "TL323X_FW")
endif()
include(${ZEPHYR_BASE}/boards/common/telink_sboot.cmake)
