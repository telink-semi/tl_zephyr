/*
 * Copyright (c) 2026 Telink Semiconductor
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>

#include <string.h>

#include "telink_unique_id.h"

/*
 * eFuse interfaces available per SoC family:
 *
 *   B92                          chip ID, declared in sys.h
 *   TL321X / TL323X / TL521X     chip ID and IEEE address, declared in efuse.h
 *   other Telink SoCs            neither
 */
#if defined(CONFIG_SOC_RISCV_TELINK_B92)
#include "sys.h"
#elif defined(CONFIG_SOC_RISCV_TELINK_TL321X) || defined(CONFIG_SOC_RISCV_TELINK_TL323X) || \
	defined(CONFIG_SOC_RISCV_TELINK_TL521X)
/* efuse.h uses drv_api_status_e; TL321X does not pull the definition in. */
#include "error_handler/error_handler.h"
#if defined(CONFIG_SOC_RISCV_TELINK_TL521X)
/* The TL521X driver package provides the functions but omits efuse.h. */
drv_api_status_e efuse_get_chip_id(unsigned char *chip_id_buff);
drv_api_status_e efuse_get_ieee_addr(unsigned char *buf);
#else
#include "efuse.h"
#endif
#endif

int soc_telink_unique_id_get(uint8_t *out, size_t out_len)
{
	if (out == NULL || out_len < TELINK_UNIQUE_ID_LEN) {
		return -EINVAL;
	}

	/* The unused upper half of the IEEE address variant stays 0x00. */
	memset(out, 0, TELINK_UNIQUE_ID_LEN);

#if defined(CONFIG_SOC_RISCV_TELINK_B92)
	/* The B9x interface reports success with a non-zero return value. */
	if (efuse_get_chip_id(out) == 0) {
		return -EIO;
	}
#elif defined(CONFIG_SOC_RISCV_TELINK_TL321X) || defined(CONFIG_SOC_RISCV_TELINK_TL323X) || \
	defined(CONFIG_SOC_RISCV_TELINK_TL521X)
#if defined(CONFIG_TELINK_UNIQUE_ID_SOURCE_IEEE_MAC)
	if (efuse_get_ieee_addr(out) != DRV_API_SUCCESS) {
		return -EIO;
	}
#else
	if (efuse_get_chip_id(out) != DRV_API_SUCCESS) {
		return -EIO;
	}
#endif
#else
	/* No eFuse unique ID interface on this SoC. */
	return -ENOTSUP;
#endif

	return 0;
}

void soc_telink_print_hex(const uint8_t *buf, size_t len)
{
	static const char digits[] = "0123456789abcdef";

	for (size_t i = 0; i < len; i++) {
		printk("%c%c", digits[buf[i] >> 4], digits[buf[i] & 0x0f]);
	}
}
