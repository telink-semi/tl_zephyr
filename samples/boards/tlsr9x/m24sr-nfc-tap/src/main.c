/*
 * Copyright (c) 2026 Telink Semiconductor
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Zephyr M24SR driver demonstration.
 * HW connection follow generated .dts node  m24sr_matter (ex: TL721)
 * - PE7 - SDA
 * - PE6 - SCL
 * - PE5 - GPO
 * - PE4 - DIS
 * Use next android application on your smartphone
 * https://play.google.com/store/apps/details?id=com.wakdev.wdnfc
 * - WRITE/Add a record/Text - Hello!
 * - WRITE/Write
 */

#include <m24sr_mbox.h>

#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

static void nfc_app_income(void *ctx, void *ndef_data, uint16_t ndef_len)
{
	ARG_UNUSED(ctx);
	LOG_HEXDUMP_INF(ndef_data, ndef_len, "income ndef");
}

static void nfc_app_outcome(void *ctx)
{
	LOG_INF("outcome ndef");
}

static void nfc_app_session(void *ctx, bool start)
{
	LOG_INF("session %s", start ? "started" : "finished");
}

int main(void)
{
	static struct m24sr_mbox_data mbox_data;

	if (m24sr_mbox_init(&mbox_data)) {
		m24sr_mbox_set_callbacks(&mbox_data, &mbox_data, nfc_app_income, nfc_app_outcome,
					 nfc_app_session);
		m24sr_mbox_set_options(&mbox_data, M24SR_MBOX_DEFAULT_MAX_NDEF_SIZE, 30000);

		static const uint8_t ndef_info[] = {
			0x00, 0x25, 0xd1, 0x01, 0x21, 0x54, 0x02, 0x65, 0x6e, 0x75,
			0x73, 0x65, 0x20, 0x27, 0x6e, 0x66, 0x63, 0x20, 0x74, 0x6f,
			0x6f, 0x6c, 0x73, 0x27, 0x20, 0x61, 0x70, 0x70, 0x6c, 0x69,
			0x63, 0x61, 0x74, 0x69, 0x6f, 0x6e, 0x2e, 0x2e, 0x2e,
		};

		if (!m24sr_mbox_send(&mbox_data, ndef_info, sizeof(ndef_info))) {
			LOG_ERR("nfc write failed");
		}
		LOG_INF("nfc inited. use 'nfc tools' application...");
	} else {
		LOG_ERR("nfc init failed");
	}
	return 0;
}
