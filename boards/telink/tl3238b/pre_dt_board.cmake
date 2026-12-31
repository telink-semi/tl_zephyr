# Copyright (c) 2026 Telink Semiconductor
# SPDX-License-Identifier: Apache-2.0

# The board directory is not named tl323x, so the SBOOT firmware directory
# cannot be derived from it; default to the shared TL323X_FW. Keep the
# variable overridable (e.g. from the command line) for bring-up tests.
if(NOT DEFINED TELINK_SOC_FW_DIR)
  set(TELINK_SOC_FW_DIR "TL323X_FW")
endif()
include(${ZEPHYR_BASE}/boards/common/telink_sboot.cmake)
