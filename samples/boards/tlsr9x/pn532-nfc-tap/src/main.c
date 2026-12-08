/*
 * Copyright (c) 2026 Telink Semiconductor
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Zephyr PN532 driver demonstration
 */

#include <pn532.h>

#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

static void nfc_on_event(enum pn532_event event, void *ctx, uint8_t *buf, size_t buf_len)
{
	ARG_UNUSED(event);
	ARG_UNUSED(ctx);
	ARG_UNUSED(buf);
	ARG_UNUSED(buf_len);
	LOG_INF("pn532_on_event");
	/* TODO: implement handler*/
}

int main(void)
{
	PN532_DATA_DEFINE(pn532_dev, pn532_matter);
	int result;

	LOG_INF("application started");
	result = pn532_init(&pn532_dev);
	if (result) {
		LOG_ERR("nfc device init failed %d", result);
		return result;
	}
	pn532_set_callback(&pn532_dev, nfc_on_event, NULL);
	LOG_INF("nfc device mailbox data loopback...\n");
	for (;;) {
		k_sleep(K_FOREVER);
	}
	result = pn532_deinit(&pn532_dev);
	if (result) {
		LOG_ERR("nfc device deinit failed %d", result);
	}
	LOG_INF("application finished");

	return result;
}
