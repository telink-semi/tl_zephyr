/*
 * Copyright (c) 2024~2026 Telink Semiconductor
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <sys.h>
#include <clock.h>
#include <gpio.h>
#include <ext_driver/ext_pm.h>
#include "rf_common.h"
#include "flash.h"
#include <watchdog.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/storage/flash_map.h>

#if (!CONFIG_PM && !CONFIG_MCUBOOT)
#include "tlx_bt.h"
#endif

#if DEBUG_GPIO_ENABLE
#include "gpio_default.h"
#endif

#if (defined(CONFIG_BT_TLX) || defined(CONFIG_IEEE802154_TELINK_TL521X))
#include "tlx_bt_flash.h"
#endif

#include <stdlib.h>

/* Drivers changes for hal_v2, so should not change castart.s, add external*/
_attribute_data_retention_sec_ unsigned int g_pm_mspi_cfg;
__attribute__((section(".ram_code_retention"))) __attribute__((noinline)) void
pm_retention_register_recover(void)
{
}

/* List of supported CCLK frequencies */
#define CLK_24MHZ  24000000u
#define CLK_48MHZ  48000000u
#define CLK_72MHZ  72000000u
#define CLK_144MHZ 144000000u

/*
 * Timeout used by pm_set_dvdd() to wait until the DMA channels have drained
 * before the core voltage changes; the transition is not allowed while a
 * transfer is in flight (see the pm_set_dvdd() documentation in pm.h).
 */
#define DVDD_DMA_TIMEOUT_US 1000

/* MID register flash size */
#define FLASH_MID_SIZE_OFFSET 16
#define FLASH_MID_SIZE_MASK   0x00ff0000

/* Power Mode value */
#if DT_ENUM_IDX(DT_NODELABEL(power), power_mode) == 0
#define POWER_MODE LDO_1P25_LDO_1P8
#elif DT_ENUM_IDX(DT_NODELABEL(power), power_mode) == 1
#define POWER_MODE DCDC_1P25_LDO_1P8
#elif DT_ENUM_IDX(DT_NODELABEL(power), power_mode) == 2
#define POWER_MODE DCDC_1P25_DCDC_1P8
#else
#error "Wrong value for power-mode parameter"
#endif

/* Vbat Type value */
#if DT_ENUM_IDX(DT_NODELABEL(power), vbat_type) == 0
#define VBAT_TYPE VBAT_MAX_VALUE_LESS_THAN_3V6
#elif DT_ENUM_IDX(DT_NODELABEL(power), vbat_type) == 1
#define VBAT_TYPE VBAT_MAX_VALUE_GREATER_THAN_3V6
#else
#error "Wrong value for vbat-type parameter"
#endif

/* Check System Clock value. */
#define CCLK_FREQ DT_PROP(DT_PATH(cpus, cpu_0), clock_frequency)
#if ((CCLK_FREQ != CLK_24MHZ) && (CCLK_FREQ != CLK_48MHZ) && (CCLK_FREQ != CLK_72MHZ) &&           \
	(CCLK_FREQ != CLK_144MHZ))
#error "Invalid clock-frequency. Supported values: 24, 48, 72, 144 MHz"
#endif
#undef CCLK_FREQ

#if CONFIG_ADC_TELINK_TL521X && defined(CONFIG_COMPILE_SDK)
/*
 * The SD ADC eFuse calibration API is part of the precompiled BLE SDK
 * library only; the SDK source tree does not export it.
 *
 * efuse_calib_sd_adc_vref() takes one enable flag per calibration group:
 * 1 loads the group gain/offset values from eFuse, 0 keeps the ATE
 * defaults compiled into the HAL.
 */
#define ADC_CALIB_SINGLE_GPIO_FLAG 1
#define ADC_CALIB_VBAT_FLAG        1
#define ADC_CALIB_DIFF_GPIO_FLAG   1

extern drv_api_status_e efuse_calib_sd_adc_vref(unsigned char calib_single_gpio_flag,
						unsigned char calib_vbat_flag,
						unsigned char calib_diff_gpio_flag);
_attribute_data_retention_sec_ unsigned int g_adc_calib_flag;
#endif

#if (defined(CONFIG_BT_TLX) || defined(CONFIG_IEEE802154_TELINK_TL521X))
/* SOC Parameters structure */
_attribute_data_retention_sec_ struct {
	unsigned char cap_freq_offset_en;
	unsigned char cap_freq_offset_value;
} soc_nvParam;

/**
 * @brief Perform SOC calibration at boot time (normal boot)
 */
void soc_load_rf_parameters_normal(void)
{
	unsigned char cap_freq_ofset;

	flash_read_page(FIXED_PARTITION_OFFSET(vendor_partition) + TLX_CALIBRATION_ADDR_OFFSET, 1,
			&cap_freq_ofset);
	if (cap_freq_ofset != 0xff) {
		soc_nvParam.cap_freq_offset_en = 1;
		soc_nvParam.cap_freq_offset_value = cap_freq_ofset;
		rf_update_internal_cap(soc_nvParam.cap_freq_offset_value);
	}
}

/**
 * @brief Perform SOC calibration at boot time (deep retention)
 */
void soc_load_rf_parameters_deep_retention(void)
{
	if (soc_nvParam.cap_freq_offset_value) {
		rf_update_internal_cap(soc_nvParam.cap_freq_offset_value);
	}
}
#endif

#if CONFIG_PM
#define RST_BIT_SET(x, n)   ((x) |= ~(n))
#define RST_BIT_CLR(x, n)   ((x) &= ~(n))
#define CLOCK_BIT_CLR(x, n) ((x) &= ~(n))

/*
 * Gate unused peripheral clocks. Some of the peripherals below are enabled by
 * sys_init()/the boot ROM; they are not used by the Matter low-power apps and
 * keeping their clocks running wastes current in the active windows.
 *
 * UART0 (console), UART1 (optional user port), MSPI (flash), ZB (802.15.4),
 * PKE, ALGM, timers and the SWIRE debug clock are intentionally kept.
 */
__attribute__((noinline)) __attribute__((section(".ram_code")))
__attribute__((optimize("O2"))) void gen_fsk_close_unused_clock(void)
{
	RST_BIT_CLR(reg_rst0, FLD_RST0_I2C);

	RST_BIT_CLR(reg_rst1, FLD_RST1_UART3);
	RST_BIT_CLR(reg_rst1, FLD_RST1_GSPI);
	RST_BIT_CLR(reg_rst1, FLD_RST1_DMA);
	RST_BIT_CLR(reg_rst1, FLD_RST1_SPISLV);

	RST_BIT_CLR(reg_rst3, FLD_RST3_QDEC1);
	RST_BIT_CLR(reg_rst3, FLD_RST3_BROM);
	RST_BIT_CLR(reg_rst3, FLD_RST3_QDEC);

	RST_BIT_CLR(reg_rst4, FLD_RST4_UART4);

	RST_BIT_CLR(reg_rst5, FLD_RST5_UART2);
	RST_BIT_CLR(reg_rst5, FLD_RST5_PEM);

	RST_BIT_CLR(reg_rst6, FLD_RST6_RZ);

	RST_BIT_CLR(reg_rst7, FLD_RST7_USB);

	CLOCK_BIT_CLR(reg_clk_en0, FLD_CLK0_LSPI_EN);
	CLOCK_BIT_CLR(reg_clk_en0, FLD_CLK0_I2C0_EN);

	CLOCK_BIT_CLR(reg_clk_en1, FLD_CLK0_UART3_EN);
	CLOCK_BIT_CLR(reg_clk_en1, FLD_CLK1_DMA_EN);
	CLOCK_BIT_CLR(reg_clk_en1, FLD_CLK1_GSPI_EN);
	CLOCK_BIT_CLR(reg_clk_en1, FLD_CLK1_SPISLV_EN);

	CLOCK_BIT_CLR(reg_clk_en3, FLD_CLK3_QDEC1_EN);
	CLOCK_BIT_CLR(reg_clk_en3, FLD_CLK3_BROM_EN);
	CLOCK_BIT_CLR(reg_clk_en3, FLD_CLK3_QDEC0_EN);

	CLOCK_BIT_CLR(reg_clk_en4, FLD_CLK4_UART4_EN);

	CLOCK_BIT_CLR(reg_clk_en5, FLD_CLK5_UART2_EN);
	CLOCK_BIT_CLR(reg_clk_en5, FLD_CLK5_PEM_EN);

	CLOCK_BIT_CLR(reg_clk_en6, FLD_CLK6_RZ_EN);

	CLOCK_BIT_CLR(reg_clk_en7, FLD_CLK7_USB1_EN);
}

#endif /* CONFIG_PM  */

/**
 * @brief Perform basic initialization at boot.
 *
 * @return 0
 */
void soc_early_init_hook(void)
{
	unsigned int cclk = DT_PROP(DT_PATH(cpus, cpu_0), clock_frequency);

#ifdef CONFIG_PM
	/* Select internal 32K for BLE PM, ASAP after boot */
	blc_pm_select_internal_32k_crystal();
#endif /* CONFIG_PM  */

	/* system init */
	sys_init(POWER_MODE, VBAT_TYPE, INTERNAL_CAP_XTAL24M);

	/* note: used to configure pmos switching time, adjusted by user. */
#if CONFIG_SOC_PMOS_SWITCH_TIME_CTL
	pm_set_peak_btr_current(PEAK_BTR_TRIM_007);
#endif /*CONFIG_SOC_PMOS_SWITCH_TIME_CTL*/

#ifdef CONFIG_PM
	/* Run the core at 48 MHz to reduce the active current. */
	cclk = CLK_48MHZ;
#endif /* CONFIG_PM */

	/* Only need for lighting to switch from zigbee to matter */
#if (!CONFIG_PM && !CONFIG_MCUBOOT)
	/* Enable clock before operate rf register */
	rf_mode_init();
	/* Reset Radio */
	rf_radio_reset();
	rf_reset_dma();
	rf_baseband_reset();

	rf_clr_irq_status(FLD_RF_IRQ_ALL);
#endif

#if CONFIG_PM
	gpio_shutdown(GPIO_ALL);
#endif /* CONFIG_PM */

	/* SWS: 1M = low power, 10K = more robust; use 10K if SWire is unstable. */
	gpio_set_up_down_res(GPIO_SWS, GPIO_PIN_PULLUP_1M);

#if CONFIG_ADC_TELINK_TL521X && defined(CONFIG_COMPILE_SDK)
	/* Load the per-chip SD ADC calibration values from eFuse. */
	g_adc_calib_flag = efuse_calib_sd_adc_vref(ADC_CALIB_SINGLE_GPIO_FLAG,
						   ADC_CALIB_VBAT_FLAG,
						   ADC_CALIB_DIFF_GPIO_FLAG);
#endif

#if (defined(CONFIG_BT_TLX) || defined(CONFIG_IEEE802154_TELINK_TL521X))
	soc_load_rf_parameters_normal();
#endif

	/* clocks init: CCLK, HCLK, PCLK */
	switch (cclk) {
	case CLK_24MHZ:
		PLL_144M_CCLK_24M_HCLK_24M_PCLK_24M_MSPI_48M;
		/* 1.0 V core: lower the frequency first, then drop DVDD */
		pm_set_dvdd(DIG_VOL_1V_MODE, DVDD_DMA_TIMEOUT_US);
		break;

	case CLK_48MHZ:
		PLL_144M_CCLK_48M_HCLK_48M_PCLK_48M_MSPI_48M;
		/* 1.0 V core: lower the frequency first, then drop DVDD */
		pm_set_dvdd(DIG_VOL_1V_MODE, DVDD_DMA_TIMEOUT_US);
		break;

	case CLK_72MHZ:
		PLL_144M_CCLK_72M_HCLK_36M_PCLK_36M_MSPI_48M;
		/* 1.0 V core: lower the frequency first, then drop DVDD */
		pm_set_dvdd(DIG_VOL_1V_MODE, DVDD_DMA_TIMEOUT_US);
		break;
	case CLK_144MHZ:
		/* 144 MHz needs the 1.1 V core: raise DVDD before switching the PLL */
		pm_set_dvdd(DIG_VOL_1V1_MODE, DVDD_DMA_TIMEOUT_US);
		PLL_144M_CCLK_144M_HCLK_72M_PCLK_72M_MSPI_48M;
		break;
	}

	/* Init Machine Timer source clock: 32 KHz RC */
	clock_32k_init(CLK_32K_RC);
#if !defined(CONFIG_MCUBOOT)
	clock_cal_32k_rc();
#endif

	/* ske is not enabled by default */
	extern void ske_dig_en(void);
	ske_dig_en();

	extern void pke_dig_en(void);
	pke_dig_en();

	/* 32k watchdog is set by hardware ,init is 5s
	 * to avoid lpd block mspi ,should open 32k wd.
	 * Temporarily disabled for debugging: keep it stopped so a long
	 * idle period does not trigger a reset.
	 */
	wd_32k_stop();

	/* MCU deep retention wakeUp */
	int deepRetWakeUp = pm_is_MCU_deepRetentionWakeup();

#if DEBUG_GPIO_ENABLE
	gpio_init(!deepRetWakeUp);
#else
	/* remove warning */
	(void)deepRetWakeUp;
#endif
}

/**
 * @brief Reset the system.
 */
void sys_arch_reboot(int type)
{
	ARG_UNUSED(type);

	protected_sys_reboot();
}

/**
 * @brief Restore SOC after deep-sleep.
 *
 * The restore path runs right after a retention wake with a cold instruction
 * cache, so keep it in RAM instead of fetching it from flash.
 */
#if CONFIG_PM
__GENERIC_SECTION(.ram_code) __attribute__((noinline))
#endif
void soc_tlx_restore(void)
{
	unsigned int cclk = DT_PROP(DT_PATH(cpus, cpu_0), clock_frequency);

	/* system init */
	sys_init(POWER_MODE, VBAT_TYPE, INTERNAL_CAP_XTAL24M);

#ifdef CONFIG_PM
	/* Keep the same 48 MHz core clock after a deep-sleep wake as at boot. */
	cclk = CLK_48MHZ;
	gen_fsk_close_unused_clock();
#endif /* CONFIG_PM */

	/*after exit from suspend or deep-retention ,start 32k wd before lpd
	 * Temporarily disabled for debugging: keep it stopped here as well,
	 * otherwise the watchdog is re-armed after every deep-sleep wake.
	 */
	wd_32k_stop();

	/* note: used to configure pmos switching time, adjusted by user. */
#if CONFIG_SOC_PMOS_SWITCH_TIME_CTL
	pm_set_peak_btr_current(PEAK_BTR_TRIM_007);
#endif /*CONFIG_SOC_PMOS_SWITCH_TIME_CTL*/

#if CONFIG_PM
	gpio_shutdown(GPIO_ALL);
#endif /* CONFIG_PM */

	/* The SWS pull configuration is retained across sleep; the boot-time
	 * setting in soc_early_init_hook() is still in effect here.
	 */

#if CONFIG_ADC_TELINK_TL521X && defined(CONFIG_COMPILE_SDK)
	if (g_adc_calib_flag == DRV_API_SUCCESS) {
		g_adc_calib_flag = efuse_calib_sd_adc_vref(ADC_CALIB_SINGLE_GPIO_FLAG,
							   ADC_CALIB_VBAT_FLAG,
							   ADC_CALIB_DIFF_GPIO_FLAG);
	}
#endif

#if (defined(CONFIG_BT_TLX) || defined(CONFIG_IEEE802154_TELINK_TL521X))
	soc_load_rf_parameters_deep_retention();
#endif

	/* clocks init: CCLK, HCLK, PCLK */
	switch (cclk) {
	case CLK_24MHZ:
		PLL_144M_CCLK_24M_HCLK_24M_PCLK_24M_MSPI_48M;
		/* 1.0 V core: lower the frequency first, then drop DVDD */
		pm_set_dvdd(DIG_VOL_1V_MODE, DVDD_DMA_TIMEOUT_US);
		break;

	case CLK_48MHZ:
		PLL_144M_CCLK_48M_HCLK_48M_PCLK_48M_MSPI_48M;
		/* 1.0 V core: lower the frequency first, then drop DVDD */
		pm_set_dvdd(DIG_VOL_1V_MODE, DVDD_DMA_TIMEOUT_US);
		break;

	case CLK_72MHZ:
		PLL_144M_CCLK_72M_HCLK_36M_PCLK_36M_MSPI_48M;
		/* 1.0 V core: lower the frequency first, then drop DVDD */
		pm_set_dvdd(DIG_VOL_1V_MODE, DVDD_DMA_TIMEOUT_US);
		break;
	case CLK_144MHZ:
		/* 144 MHz needs the 1.1 V core: raise DVDD before switching the PLL */
		pm_set_dvdd(DIG_VOL_1V1_MODE, DVDD_DMA_TIMEOUT_US);
		PLL_144M_CCLK_144M_HCLK_72M_PCLK_72M_MSPI_48M;
		break;
	}

	/* ske is not enabled by default */
	extern void ske_dig_en(void);
	ske_dig_en();

	/* pke enable */
	extern void pke_dig_en(void);
	pke_dig_en();

	/* MCU deep retention wakeUp */
	int deepRetWakeUp = pm_is_MCU_deepRetentionWakeup();

#if DEBUG_GPIO_ENABLE
	gpio_init(!deepRetWakeUp);
#else
	/* remove warning */
	(void)deepRetWakeUp;
#endif
}

#include "flash/flash_common.h"
#include "flash_base.h"
/**
 * @brief       This function is used to set the use of four lines when reading and writing flash.
 * @param[in]   flash_mid   - the mid of flash.
 * @return      1: success, 0: error, 2: mid is not supported.
 */
unsigned char flash_set_4line_read_write(unsigned int flash_mid)
{
	unsigned char status = flash_4line_en(flash_mid);

	if (status == 1) {
		flash_read_page = flash_4read;
		flash_set_rd_xip_config_sram(FLASH_X4READ_CMD);
		flash_write_page = flash_quad_page_program;
	}

	return status;
}

/**
 * @brief Check mounted flash size (should be greater than in .dts).
 */
static int soc_tlx_check_flash(void)
{
	static const size_t dts_flash_size = DT_REG_SIZE(DT_CHOSEN(zephyr_flash));
	size_t hw_flash_size = 0;
	flash_capacity_e hw_flash_cap;
	uint32_t mid;

	mid = flash_read_mid();
	hw_flash_cap = (flash_capacity_e)((mid & FLASH_MID_SIZE_MASK) >> FLASH_MID_SIZE_OFFSET);

#if defined(CONFIG_TELINK_TLX_2_WIRE_SPI_ENABLE) && CONFIG_TELINK_TLX_2_WIRE_SPI_ENABLE
#else
	/* Enable Quad SPI (4x) read and write mode */
	if (flash_set_4line_read_write(mid) != 1) {
		printk("!!! Error: Failed to switch flash model 0x%X to quad mode\n", mid);
	}
#endif

	switch (hw_flash_cap) {
	case FLASH_SIZE_1M:
		hw_flash_size = 1 * 1024 * 1024;
		break;
	case FLASH_SIZE_2M:
		hw_flash_size = 2 * 1024 * 1024;
		break;
	case FLASH_SIZE_4M:
		hw_flash_size = 4 * 1024 * 1024;
		break;
	case FLASH_SIZE_8M:
		hw_flash_size = 8 * 1024 * 1024;
		break;
	case FLASH_SIZE_16M:
		hw_flash_size = 16 * 1024 * 1024;
		break;
	default:
		break;
	}

	if (hw_flash_size < dts_flash_size) {
		printk("!!! flash error: expected (.dts) %u, actually %u\n", dts_flash_size,
		       hw_flash_size);
		abort();
	}

	return 0;
}

SYS_INIT(soc_tlx_check_flash, POST_KERNEL, 0);
