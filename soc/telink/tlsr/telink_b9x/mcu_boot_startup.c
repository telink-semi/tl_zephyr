/*
 * Copyright (c) 2024 Telink Semiconductor
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/drivers/uart.h>
#include <bootutil/bootutil_log.h>
#include <zephyr/sys/crc.h>

#include "gpio.h"
#if CONFIG_SOC_RISCV_TELINK_B92
#include <zephyr/dt-bindings/pinctrl/b92-pinctrl.h>
#endif

#include "telink_unique_id.h"

BOOT_LOG_MODULE_REGISTER(telink_b9x_mcuboot);

static bool telink_b9x_mcu_boot_startup(void);

void __wrap_main(void)
{
	if (telink_b9x_mcu_boot_startup()) {
		extern void __real_main(void);

		__real_main();
	}
}

static __maybe_unused void print_buffer(const uint8_t *buf, size_t len)
{
	for (size_t i = 0; i < len; i++) {
		printk("%c", buf[i]);
	}
}

/* Vendor specific code during MCUBoot startup */
static bool telink_b9x_mcu_boot_startup(void)
{
	bool result = true; /* run MCUBoot main */

#if CONFIG_SOC_RISCV_TELINK_B92
	bool show_chip_id = false;

	/* Check if Console UART RX line is at low level - shorted to ground */
	const struct device *const uart_con = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));

	if (device_is_ready(uart_con)) {
		/*
		 * Read the RX pin as GPIO instead of using uart_drv_cmd(): that helper
		 * waits for the transmitter to be idle, which never happens before the
		 * first byte is sent. Keep this in sync with the TLx handler.
		 */
#define UART_RX_PINMUX DT_PROP(DT_PINCTRL_BY_IDX(DT_NODELABEL(uart0), 0, 1), pinmux)
		gpio_pin_e uart_rx = B9x_PINMUX_GET_PIN(UART_RX_PINMUX);

		gpio_function_dis(uart_rx);
		gpio_output_dis(uart_rx);
		gpio_input_en(uart_rx);
		gpio_set_up_down_res(uart_rx, GPIO_PIN_PULLUP_10K);

		if (gpio_get_level(uart_rx) == 0) {
			show_chip_id = true;
		}
	} else {
		BOOT_LOG_ERR("uart console not ready");
	}

	if (show_chip_id) {
		/* Same frame as the TLx handler: aa 12 <16-byte ID> <crc16> 55 */
		uint8_t chip_id[21] = { 0 };

		if (soc_telink_unique_id_get(chip_id + 2, TELINK_UNIQUE_ID_LEN) == 0) {
			uint16_t chip_id_crc =
				crc16_itu_t(0, chip_id + 2, TELINK_UNIQUE_ID_LEN);

			chip_id[0] = 0xaa;
			chip_id[1] = 0x12;
			chip_id[18] = chip_id_crc & 0x00ff;
			chip_id[19] = chip_id_crc >> 8;
			chip_id[20] = 0x55;
			print_buffer(chip_id, sizeof(chip_id));
			printk("\nCHIP_ID:");
			soc_telink_print_hex(chip_id, sizeof(chip_id));
			printk("\n");
		} else {
			BOOT_LOG_ERR("chip id read error");
		}
	}
#endif /* CONFIG_SOC_RISCV_TELINK_B92 */
	return result;
}
