/*
 * Copyright (c) 2023-2026 Telink
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/settings/settings.h>

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(ot_ble_le_task, LOG_LEVEL_INF);

#include "tlx_bt_init.h"
#include "thd_task.h"

/* Defined in tlx_bt_init.c: true = RF is currently owned by 802.15.4 */
extern volatile bool tlx_rf_802154_mode;

/* Channel Sounding RAS Reflector integration */
#define BT_UUID_RAS_SERVICE_VAL 0x185B

#if CONFIG_BT_TLX_CHANNEL_SOUNDING
extern void cs_reflector_init(void);
extern void cs_reflector_on_connected(struct bt_conn *conn, uint8_t err);
extern void cs_reflector_on_disconnected(struct bt_conn *conn);
#endif

/* ============================================================
 * BLE Peripheral section
 * ============================================================
 */

static const struct bt_data ad[] = {
	BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
	BT_DATA_BYTES(BT_DATA_UUID16_SOME, BT_UUID_RAS_SERVICE_VAL & 0xFF,
		      (BT_UUID_RAS_SERVICE_VAL >> 8) & 0xFF),
};

static const struct bt_data sd[] = {
	BT_DATA(BT_DATA_NAME_COMPLETE, CONFIG_BT_DEVICE_NAME, sizeof(CONFIG_BT_DEVICE_NAME) - 1),
};

static void connected(struct bt_conn *conn, uint8_t err)
{
	if (err) {
		printk("Connection failed, err 0x%02x %s\n", err, bt_hci_err_to_str(err));
	} else {
		printk("Connected\n");
	}
#if CONFIG_BT_TLX_CHANNEL_SOUNDING
	cs_reflector_on_connected(conn, err);
#endif
}

static void disconnected(struct bt_conn *conn, uint8_t reason)
{
	printk("Disconnected, reason 0x%02x %s\n", reason, bt_hci_err_to_str(reason));
#if CONFIG_BT_TLX_CHANNEL_SOUNDING
	cs_reflector_on_disconnected(conn);
#endif
}

BT_CONN_CB_DEFINE(conn_callbacks) = {
	.connected = connected,
	.disconnected = disconnected,
};

#if 0
/* Disable BLE: hand RF over to 802.15.4 (the original dual_mode_suspend logic) */
static void ble_disable(void)
{
	tlx_bt_802154_dual_mode_disable();

	/* Wait for RF to park back to BLE mode (timeout 1000 ms) */
	for (uint32_t waited_ms = 0; tlx_rf_802154_mode; waited_ms += 10) {
		if (waited_ms >= 1000) {
			LOG_ERR("RF failed to park in BLE mode, skip BLE teardown");
			return;
		}
		k_sleep(K_MSEC(10));
	}

	bt_le_adv_stop();

	if (bt_disable()) {
		LOG_ERR("bt_disable failed, continue with 802.15.4 revival");
	}

	tlx_bt_802154_dual_mode_suspend();

	LOG_INF("BLE off: RF owned by 802.15.4");
}

extern void bt_le_adv_restart(void);

/* Enable BLE: restore Thread + BLE coexistence */
static void ble_enable(void)
{
	/* 1. Revert 802.15.4 ownership and park back to BLE mode */
	tlx_bt_802154_dual_mode_resume();

	/* 2. Re-init BLE host+controller:
	 *    hci_tlx_open -> tlx_bt_controller_init()
	 *      -> rf_radio_reset() + rf_drv_ble_init()   (RF back to BLE)
	 *      -> tlx_bt_802154_dual_mode_enable()       (re-register mode-change/ISR callbacks)
	 *      -> tlx_bt_irq_init()                      (reconnect IRQ_ZB_RT to rf_irq_handler)
	 */
	int err = bt_enable(NULL);

	if (err) {
		LOG_ERR("bt_enable failed (%d), rollback to 802.15.4", err);
		tlx_bt_802154_dual_mode_suspend();
		return;
	}

	/* Reload bonded keys (bt_disable() clears them via bt_keys_reset) */
	if (IS_ENABLED(CONFIG_SETTINGS)) {
		settings_load();
	}

	/* 3. Restart advertising */
	bt_le_adv_restart();

	/* Same as the boot-time bt_le_task_init(): give the BLE controller thread a
	 * window to run (broadcast / connection / connection parameter update) before
	 * the Thread insert task starts switching the RF. k_sleep() lets the BLE
	 * thread run, unlike k_busy_wait() which would keep it starved.
	 */
	/* k_sleep(K_SECONDS(1)); */

	/* 4. Restore insert-task time-sharing: 802.15.4 runs in the BLE scheduler again.
	 *    The switch_to_802154_mode() callback then resumes OT threads + gives ready_sem
	 */
	tlksdk_thd_enableInsertTask1(0x01);

	LOG_INF("BLE on: Thread + BLE coexist");
}

/* Stop advertising 60 seconds after it was started */
#define BLE_STOP_DELAY   K_SECONDS(60)
/* Re-enable BLE 120 seconds after it was stopped */
#define BLE_ENABLE_DELAY K_SECONDS(120)

static void ble_enable_work_handler(struct k_work *work)
{
	ARG_UNUSED(work);

	printk("BLE stopped for %d s, re-enabling\n", 120);

	ble_enable();
}

static K_WORK_DELAYABLE_DEFINE(ble_enable_work, ble_enable_work_handler);

static void ble_stop_work_handler(struct k_work *work)
{
	ARG_UNUSED(work);

	ble_disable();

	printk("Advertising stopped after %d s\n", 60);

	k_work_schedule(&ble_enable_work, BLE_ENABLE_DELAY);
}

static K_WORK_DELAYABLE_DEFINE(ble_stop_work, ble_stop_work_handler);
#endif

static void bt_ready(void)
{
	int err;

	printk("Bluetooth initialized\n");

	err = bt_le_adv_start(BT_LE_ADV_CONN_FAST_1, ad, ARRAY_SIZE(ad), sd, ARRAY_SIZE(sd));
	if (err) {
		printk("Advertising failed to start (err %d)\n", err);
		return;
	}

	printk("Advertising successfully started\n");

	/* k_work_schedule(&ble_stop_work, BLE_STOP_DELAY); */
}

/* Restart advertising after BLE has been re-enabled */
void bt_le_adv_restart(void)
{
	bt_ready();
}

/*
 * static void auth_cancel(struct bt_conn *conn)
 * {
 *	char addr[BT_ADDR_LE_STR_LEN];
 *
 *	bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));
 *
 *	printk("Pairing cancelled: %s\n", addr);
 * }
 *
 * static struct bt_conn_auth_cb auth_cb_display = {
 *	.cancel = auth_cancel,
 * }
 */

void bt_le_task_init(void)
{
	int err;

	err = bt_enable(NULL);
	if (err) {
		printk("Bluetooth init failed (err %d)\n", err);
		return;
	}

	/* Load bonded keys from flash so reconnects skip re-pairing. */
	if (IS_ENABLED(CONFIG_SETTINGS)) {
		settings_load();
	}
#if CONFIG_BT_TLX_CHANNEL_SOUNDING
	/* Initialize Channel Sounding RAS Reflector */
	cs_reflector_init();
#endif

	bt_ready();

	/* bt_conn_auth_cb_register(&auth_cb_display); */

	while (1) {
		k_sleep(K_SECONDS(1));
		static int i;

		if (i == 0) {
			i = 1;
			/* tlksdk_thd_enableFlexibleTask(THD_TASK_ENABLE); */
			tlksdk_thd_enableInsertTask1(0x01);
		}
	}
}
