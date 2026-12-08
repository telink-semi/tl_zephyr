/*
 * Copyright (c) 2026 Telink Semiconductor
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * PN532 passive tag emulator driver with ISO/IEC 7816-4 APDU exchange demonstration
 * This driver is designed to use in Matter project and proceed NFC commissioning.
 * - After application starts put PC reader ACR122U close to PN532 NFC RFID module.
 * - Start Matter chip-tool (/chip-tool pairing nfc-thread 1234 hex:<dataset> 20202021 3840)
 * - In traces you should see correct response on select and next income PBKDFParamRequest
 */

#include <pn532.h>

#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

static void nfc_on_event(enum pn532_event event, void *ctx, uint8_t *buf, size_t buf_len)
{
	struct pn532_data *data = (struct pn532_data *)ctx;
	int result;

	switch (event) {
	case PN532_EVENT_SESSION_ON:
		LOG_INF("nfc session started");
		break;
	case PN532_EVENT_SESSION_OFF:
		LOG_INF("nfc session finished");
		break;
	case PN532_EVENT_DATA_RECEIVED:
		LOG_HEXDUMP_INF(buf, buf_len, "nfc apdu received");

		static const uint8_t apdu_select_matter[] = {
			0x00, 0xa4, 0x04, 0x0c, 0x09, 0xa0, 0x00, 0x00,
			0x09, 0x09, 0x8a, 0x77, 0xe4, 0x01, 0x00,
		};
		static const uint8_t apdu_select_matter_resp[] = {
			0x01, 0x00, 0x0f, 0x00, 0xff, 0xf1, 0x80, 0x01, 0x90, 0x00,
		};

		if (buf_len == sizeof(apdu_select_matter) &&
		    !memcmp(buf, apdu_select_matter, sizeof(apdu_select_matter))) {
			LOG_INF("select received");
			result = pn532_send(data, apdu_select_matter_resp,
					    sizeof(apdu_select_matter_resp));
			if (result) {
				LOG_ERR("nfc send response failed");
			}
		}
		break;
	case PN532_EVENT_DATA_SENT:
		LOG_INF("nfc apdu sent");
		break;
	default:
		LOG_ERR("nfc device unhandled event %u", event);
		break;
	}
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
	pn532_set_callback(&pn532_dev, nfc_on_event, &pn532_dev);
	LOG_INF("nfc waiting chip-tool...");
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
