/*
 * Copyright (c) 2024 Telink Semiconductor
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/drivers/uart.h>
#include <bootutil/bootutil_log.h>
#include <zephyr/sys/crc.h>

#include "telink_unique_id.h"

BOOT_LOG_MODULE_REGISTER(telink_b9x_mcuboot);

static bool telink_b9x_mcu_boot_startup(void);
static __maybe_unused void printk_buf(const char *comment, void *buf, size_t buf_len);

void __wrap_main(void)
{
	if (telink_b9x_mcu_boot_startup()) {
		extern void __real_main(void);

		__real_main();
	}
}

/* Vendor specific code during MCUBoot startup */
static bool telink_b9x_mcu_boot_startup(void)
{
	bool result = true; /* run MCUBoot main */

	BOOT_LOG_INF("telink B9x MCUBoot on early boot");
#if CONFIG_SOC_RISCV_TELINK_B92
	bool show_chip_id = false;

	/* Check if Console UART RX line is at low level - shorted to ground */
	const struct device *const uart_con = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));

	if (device_is_ready(uart_con)) {
		/* Get UART pins count shorted to ground */
		int pins_gnd = uart_drv_cmd(uart_con, 0, 0);

		if (pins_gnd >= 0) {
			if (pins_gnd > 0) {
				show_chip_id = true;
			}
		} else {
			BOOT_LOG_ERR("can't count uart shorted to GND pins");
		}
	} else {
		BOOT_LOG_ERR("uart console not ready");
	}

	if (show_chip_id) {
		uint8_t chip_id[TELINK_UNIQUE_ID_LEN + 2];

		if (soc_telink_unique_id_get(chip_id, TELINK_UNIQUE_ID_LEN) == 0) {
			uint16_t chip_id_crc = crc16_itu_t(0, chip_id, TELINK_UNIQUE_ID_LEN);

			chip_id[TELINK_UNIQUE_ID_LEN] = chip_id_crc & 0x00ff;
			chip_id[TELINK_UNIQUE_ID_LEN + 1] = chip_id_crc >> 8;
			printk_buf("chip id", chip_id, sizeof(chip_id));
		} else {
			BOOT_LOG_ERR("chip id read error");
		}
	}
#endif /* CONFIG_SOC_RISCV_TELINK_B92 */
	return result;
}

static __maybe_unused void printk_buf(const char *comment, void *buf, size_t buf_len)
{
	static const char digits[] = "0123456789abcdef";
	uint8_t *bytes = buf;

	/* The nano cbprintf package used by MCUboot ignores the "%02x" padding. */
	printk("%s[%u]:", comment, buf_len);
	for (size_t i = 0; i < buf_len; ++i) {
		printk(" %c%c", digits[bytes[i] >> 4], digits[bytes[i] & 0x0f]);
	}
	printk("\n");
}
