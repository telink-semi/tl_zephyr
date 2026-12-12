# Telink Zephyr SDK Release Note

[![Version](https://img.shields.io/badge/Version-tl__v1.6.1--beta--v4.1.0-blue?style=flat-square)](https://github.com/telink-semi/tl_zephyr/releases/tag/tl_v1.6.1-beta-v4.1.0)
[![License](https://img.shields.io/badge/License-Apache%202.0-red?style=flat-square)](../../../LICENSE)
[![Zephyr](https://img.shields.io/badge/Zephyr-v4.1.0-green?style=flat-square)](https://github.com/zephyrproject-rtos/zephyr/releases/tag/v4.1.0)

***

- **Release Type:** Pre-Release
- **Tag Version:** tl\_v1.6.1-beta-v4.1.0
- **Branch:** dev-tlk_v4.1


***

## 📖 Introduction

This release is based on the latest commit of the `dev-tlk_v4.1` branch and is the follow-up to the tl\_v1.6.0 release. It adds support for the TL322X A2 and TL523X A0 chip revisions, along with a hardware TRNG-backed entropy driver and UART driver updates for the TL5X family. It also improves the TLX and TL521X IEEE 802.15.4 drivers with promiscuous mode, packet timestamping, and hardened TX security handling, defaults TL323X BLE/802.15.4 coexistence builds to a unified 160 KB SRAM layout, and enables one central and one peripheral connection by default for BLE multirole. In addition, it adds I2C ACK probing for bus scanning, TL521X MCUboot chip-ID output, an M24SR NFC tag sample, and IPv6 `PKTINFO` fixes for `recvmsg()`, and upgrades Mbed TLS to 3.6.6 to fix CVE-2026-25835 and CVE-2026-34871.

### Based on Upstream Zephyr v4.1.0

This release is based on upstream Zephyr **v4.1.0** (tag [`v4.1.0`](https://github.com/zephyrproject-rtos/zephyr/releases/tag/v4.1.0)). For the full list of upstream changes, see:

- [Zephyr v4.1.0 Release Notes](https://github.com/zephyrproject-rtos/zephyr/blob/main/doc/releases/release-notes-4.1.rst)
- [Zephyr v4.1.0 Migration Guide](https://github.com/zephyrproject-rtos/zephyr/blob/main/doc/releases/migration-guide-4.1.rst) — recommended reading when upgrading from a previous Zephyr version, as upstream v4.1.0 introduced several API and Kconfig changes (Bluetooth HCI driver API rewrite, pipe API rework, removed/deprecated options, etc.).

For environment setup, see the [Telink Zephyr SDK Getting Started Guide](../getting_started/index.md).

***

## 🆕 Changes in tl_v1.6.1-beta

This release brings the following changes on top of tl\_v1.6.0:

- **TL322X A2 and TL523X A0 chip support:** Validated Zephyr samples for the TL322X A2 and TL523X A0 platform ([#921](https://github.com/telink-semi/tl_zephyr/pull/921))
- **New features:**
  - Implement the TL5X hardware TRNG entropy driver ([#921](https://github.com/telink-semi/tl_zephyr/pull/921))
  - Default BLE multirole to one central and one peripheral connection ([#904](https://github.com/telink-semi/tl_zephyr/pull/904))
  - Add promiscuous mode, RX/TX timestamps, and hardened TX security handling to the TLX and TL521X IEEE 802.15.4 drivers ([#913](https://github.com/telink-semi/tl_zephyr/pull/913))
  - Support zero-length `i2c_master_write` for ACK probing and bus scanning on the B9x and TLX I2C drivers ([925dd11](https://github.com/telink-semi/tl_zephyr/commit/925dd1164326428cf34191789fd57ccc5fa99431))
  - Print the chip ID from the TL521X MCUboot startup hook when the UART0 RX pin is grounded ([#912](https://github.com/telink-semi/tl_zephyr/pull/912))
  - Add the `m24sr-nfc-tap` sample for the M24SR NFC tag ([c083b42](https://github.com/telink-semi/tl_zephyr/commit/c083b42e2acf3616ba921f4d30d91e0423ae66d7))
- **SoC:**
  - Default TL323X BLE/802.15.4 coexistence builds to a unified 160 KB SRAM layout ([#916](https://github.com/telink-semi/tl_zephyr/pull/916))
  - Rename the TL521X IEEE 802.15.4 Kconfig options to the TLX family names: `IEEE802154_TLX_BLE_COEXIST`, `IEEE802154_TLX_OPTIMIZATION`, and `IEEE802154_TLX_ACTIVE_STAGE_OPTIMIZATION` ([#918](https://github.com/telink-semi/tl_zephyr/pull/918))
  - Disable `SOC_PMOS_SWITCH_TIME_CTL` by default on TL521X and TL323X ([#921](https://github.com/telink-semi/tl_zephyr/pull/921))
- **Bug fixes:**
  - Fix IPv6 `PKTINFO` in `recvmsg()`: use `IPV6_PKTINFO` instead of `IPV6_RECVPKTINFO` and report the interface the packet was received on ([fc40a2e](https://github.com/telink-semi/tl_zephyr/commit/fc40a2e82b81d159077dd8de8c7365603b04fdda), [cea29a3](https://github.com/telink-semi/tl_zephyr/commit/cea29a3fbca65fa290b85c87c953bcbfe8e0db7))
- **Dependencies:**
  - Update `hal_telink` to `74c5802` and `telink_ble_sdk` to `802788a`
  - Upgrade Mbed TLS to 3.6.6 to fix CVE-2026-25835 and CVE-2026-34871 ([#915](https://github.com/telink-semi/tl_zephyr/pull/915))

***

## 📋 Version Information

### Zephyr SDK & Toolchain

| Component                 | Version              |
| ------------------------- | -------------------- |
| **Host OS (recommended)** | Ubuntu 24.04 LTS     |
| **Zephyr SDK Version**    | Telink Zephyr v4.1.0 |
| **Zephyr SDK**            | 0.17.0               |
| **Toolchain**             | riscv64-zephyr-elf   |

> **Note:** Only the `riscv64-zephyr-elf` toolchain (from Zephyr SDK 0.17.0) is validated for Telink SoCs. The experimental IAR compiler support introduced in upstream Zephyr v4.1.0 is **not** tested with this release. GCC-based `riscv64-zephyr-elf` is the recommended and only supported toolchain. Ubuntu 24.04 LTS is the recommended host OS.

### Telink SDK

| Property         | Value                  |
| ---------------- | ---------------------- |
| **Tag Name**     | tl\_v1.6.1-beta-v4.1.0 |
| **Release Type** | Pre-Release            |

### Chip & Hardware Versions

📦 **Chip Versions**

| Chip Family | Versions |
| ----------- | -------- |
| TL322X      | A2       |
| TL523X      | A0       |

🔧 **Hardware EVK Versions**

| Chip   | EVK Version    |
| ------ | -------------- |
| TL322X | C1T371A20_V1.2 |
| TL523X | C1T446A20_V1.0 |

***

## ✨ Highlights

| Category          | Details                                                                              |
| ----------------- | ------------------------------------------------------------------------------------ |
| **Chip Support**  | TL322X A2 and TL523X A0 support with validated Zephyr samples                        |
| **IEEE 802.15.4** | Promiscuous mode, RX/TX timestamps, and hardened TX security handling for TLX/TL521X |
| **BLE**           | Multirole defaults to one central and one peripheral connection                      |
| **SoC**           | Unified 160 KB SRAM layout by default for TL323X coexistence builds                  |
| **Drivers**       | TL5X TRNG entropy driver; I2C ACK probing; TL521X MCUboot chip-ID output             |
| **Samples**       | M24SR NFC tag sample                                                                 |
| **Security**      | Mbed TLS 3.6.6, fixing CVE-2026-25835 and CVE-2026-34871                             |

This release extends the tl\_v1.6.0 line with TL322X A2 and TL523X A0 support, IEEE 802.15.4 driver improvements, BLE multirole defaults, a unified SRAM layout for TL323X coexistence builds, and a Mbed TLS security update.

***

## 🆕 New Features

- ✅ TL322X A2 and TL523X A0 chip support with validated Zephyr samples ([#921](https://github.com/telink-semi/tl_zephyr/pull/921));
- ✅ TL5X hardware TRNG entropy driver ([#921](https://github.com/telink-semi/tl_zephyr/pull/921));
- ✅ BLE multirole defaults: one central and one peripheral connection ([#904](https://github.com/telink-semi/tl_zephyr/pull/904));
- ✅ IEEE 802.15.4 promiscuous mode, RX/TX timestamps, and hardened TX security handling for the TLX and TL521X drivers ([#913](https://github.com/telink-semi/tl_zephyr/pull/913));
- ✅ Unified 160 KB SRAM layout by default for TL323X BLE/802.15.4 coexistence builds ([#916](https://github.com/telink-semi/tl_zephyr/pull/916));
- ✅ I2C ACK probing and bus scanning on the B9x and TLX I2C drivers ([925dd11](https://github.com/telink-semi/tl_zephyr/commit/925dd1164326428cf34191789fd57ccc5fa99431));
- ✅ TL521X MCUboot chip-ID output ([#912](https://github.com/telink-semi/tl_zephyr/pull/912));
- ✅ M24SR NFC tag sample ([c083b42](https://github.com/telink-semi/tl_zephyr/commit/c083b42e2acf3616ba921f4d30d91e0423ae66d7)).

***

## 🐛 Bug Fixes

| Issue | Component | Description |
| ----- | --------- | ----------- |
| [fc40a2e](https://github.com/telink-semi/tl_zephyr/commit/fc40a2e82b81d159077dd8de8c7365603b04fdda) | Networking | Fix `recvmsg()` using `IPV6_RECVPKTINFO` instead of `IPV6_PKTINFO` when inserting the pktinfo ancillary data |
| [cea29a3](https://github.com/telink-semi/tl_zephyr/commit/cea29a3fbca65fa290b85c87c953bcbfe8e0db7) | Networking | Report the interface the packet was received on, instead of the socket's bound interface, in the IPv6 `PKTINFO` data of `recvmsg()` |
| [#918](https://github.com/telink-semi/tl_zephyr/pull/918) | IEEE 802.15.4 | Fix the TL521X retention build link failure caused by TL521X-specific RF feature options |
| [#913](https://github.com/telink-semi/tl_zephyr/pull/913) | IEEE 802.15.4 | Stop transmitting a frame when TX security processing fails, instead of transmitting it unmodified; reject received frames without a sequence number or with a reserved frame version |

***

## 🔧 API & Kconfig Changes

### Telink-Specific Changes

No new Telink-specific API or Kconfig changes in this release.

### Upstream Inherited Changes

This release inherits all upstream Zephyr v4.1.0 API and Kconfig changes.

For the complete list, see the upstream [Zephyr v4.1.0 Release Notes — API Changes](https://docs.zephyrproject.org/latest/releases/release-notes-4.1.html#api-changes) and the [Migration Guide](https://github.com/zephyrproject-rtos/zephyr/blob/main/doc/releases/migration-guide-4.1.rst).

***

## 📦 Updates / Dependencies

| Component                 | Repository                                                   | Commit                                                       | Notes                                                        |
| ------------------------- | ------------------------------------------------------------ | ------------------------------------------------------------ | ------------------------------------------------------------ |
| **Telink BLE SDK**        | [telink-semi/tl\_ble\_sdk\_zephyr](https://github.com/telink-semi/tl_ble_sdk_zephyr) | [`802788a`](https://github.com/telink-semi/tl_ble_sdk_zephyr/commit/802788a39935868ff39236f3c2c4475f9f2cb885) | Updated from `8c43a9d`; TL322X A2 and TL523X A0 support; TL323X/TL721X library update; template eFuse APIs for TL521X; I2C ACK probing; fetch via `./hal_v2/fetch_sdk.sh` (hal\_v2) or `west blobs fetch hal_telink` (hal\_v1) |
| **Telink HAL Zephyr**     | [telink-semi/hal\_telink](https://github.com/telink-semi/hal_telink) | [`74c5802`](https://github.com/telink-semi/hal_telink/commit/74c58029298d9e8c206cd41e5d4949849ea49e14) | Updated from `3cc9054`; TL322X A2 and TL523X A0 support; BLE multirole connection defaults (one master and one slave); I2C ACK probing |
| **Mbed TLS**              | [zephyrproject-rtos/mbedtls](https://github.com/zephyrproject-rtos/mbedtls) | [`11c0f18`](https://github.com/zephyrproject-rtos/mbedtls/commit/11c0f18ab888fed4363eeeb43fd734246dc3c93b) | Updated from `4952e13` (3.6.2) to 3.6.6; fixes CVE-2026-25835 and CVE-2026-34871 ([#915](https://github.com/telink-semi/tl_zephyr/pull/915)) |
| **MCUBoot**               | [telink-semi/tl\_mcuboot](https://github.com/telink-semi/tl_mcuboot) | [`ce0da85`](https://github.com/telink-semi/tl_mcuboot/commit/ce0da85c39c749df49b0ec62b33d2ecdea24c927) | Unchanged since tl\_v1.4.1; bootloader required for OTA/DFU    |
| **OpenThread Telink**     | [telink-semi/tl\_openthread](https://github.com/telink-semi/tl_openthread) | [`542aaab`](https://github.com/telink-semi/tl_openthread/commit/542aaab44e1308e1a8a24573dfbd413fade342ee) | Unchanged since tl\_v1.4.1; OpenThread source adapted for Telink |
| **OpenThread Telink Lib** | [telink-semi/tl\_openthread\_libs](https://github.com/telink-semi/tl_openthread_libs) | [`bb57bac`](https://github.com/telink-semi/tl_openthread_libs/commit/bb57bac0857cdf4f408894ffdd9c8469d25c66cb) | Unchanged since tl\_v1.5.0; pre-built OpenThread library for Telink |
| **Telink XZ (LZMA)**      | [telink-semi/tl\_xz](https://github.com/telink-semi/tl_xz) | [`831f338`](https://github.com/telink-semi/tl_xz/commit/831f338fd6784661d3bec62fd01060ee4d7d373d) | Unchanged since tl\_v1.4.1; LZMA compression library module (`modules/lib/lzma`) |
| **NFC ST25DV**            | [telink-semi/nfc\_st25dv](https://github.com/telink-semi/nfc_st25dv) | [`f7e03b0`](https://github.com/telink-semi/nfc_st25dv/commit/f7e03b0616e454fed9a02c7c612a17e20b8af616) | Unchanged since tl\_v1.5.0; NFC subsystem module |
| **Telink ST25DV**         | [telink-semi/tl\_st25dv](https://github.com/telink-semi/tl_st25dv) | [`1b6e0c4`](https://github.com/telink-semi/tl_st25dv/commit/1b6e0c496b7a23392dcc48d8bce2d8955426dde5) | Unchanged since tl\_v1.5.0; Telink ST25DV tag module |

### Dependency Changes Since tl\_v1.6.0

- `hal_telink`: `3cc9054` → `74c5802`
- `telink_ble_sdk`: `8c43a9d` → `802788a`
- `mbedtls`: `4952e13` → `11c0f18` (3.6.2 → 3.6.6)
- `tl_mcuboot`, `tl_openthread`, `tl_openthread_libs`, `tl_xz`, `nfc_st25dv`, and `tl_st25dv` remain unchanged from tl\_v1.6.0.

***

## ⚠️ Known Issues and Limitations

- **TL521X HAL:** TL521X uses **hal_v2** in this release. The BLE SDK is fetched automatically via `west update`. Use `fetch_sdk.sh` only to pin a non-default commit.
- **Toolchain:** Only `riscv64-zephyr-elf` is validated for Telink SoCs. Other toolchains (e.g. experimental IAR) are not tested.
- **spi_flash sample:** The `samples/drivers/spi_flash` sample now includes a `tl5218x.overlay` to enable the external SPI NOR flash (P25Q16) on the GSPI bus.

***

## 📌 Important Notes

- Use `west update` to automatically pull `telink_ble_sdk` along with other modules.
- To manually fetch or pin a specific `telink_ble_sdk` commit, run `./hal_v2/fetch_sdk.sh {REPO_URL} {COMMIT_HASH}` inside `modules/hal/telink/`. For this release: `./hal_v2/fetch_sdk.sh https://github.com/telink-semi/tl_ble_sdk_zephyr.git 802788a39935868ff39236f3c2c4475f9f2cb885`
- **TL521X UART0 RX pin:** The TL5218X boards now use PB6 as the UART0 RX pin by default (previously PB0), so the same firmware works on both TL5218C-EVK40D and 2 MB TL5218X boards. Update your wiring or override the `uart0` pinctrl configuration in a board overlay if you rely on PB0. In MCUboot builds, grounding the UART0 RX pin during startup prints the chip ID ([#912](https://github.com/telink-semi/tl_zephyr/pull/912)).
- **IEEE 802.15.4 TX security:** On the TLX and TL521X drivers, a frame is no longer transmitted when its security processing fails; the driver returns `-EIO` instead. Check the return value of TX calls if your application relied on the previous behavior ([#913](https://github.com/telink-semi/tl_zephyr/pull/913)).
- For full environment setup instructions, refer to the [Telink Zephyr SDK Getting Started Guide](../getting_started/index.md) or the [Telink Matter Developer Guide](https://doc.telink-semi.cn/doc/en/software/res/sdk/matter/telink_matter_developer_guide_en/).

***

## 📊 Resource Usage (Code Size)

This section shows the RAM and ROM usage for Zephyr samples on Telink platforms.
This release focuses on the TL521X platform (always-on, non-PM mode); TL323X and
TL721X samples are included as compile-verified reference data.

**Build environment:**

| Property         | Value                                                                              |
| ---------------- | ---------------------------------------------------------------------------------- |
| Zephyr SDK       | 0.17.0                                                                             |
| Toolchain        | `riscv64-zephyr-elf`                                                               |
| Extra CMake flag | `-DCONFIG_COMPILER_WARNINGS_AS_ERRORS=y`                                           |
| Debug logging    | Enabled (per sample default)                                                       |
| Reproduce        | `west build -p auto -b <board> <sample> -- -DCONFIG_COMPILER_WARNINGS_AS_ERRORS=y` |

> **Note:** The numbers below are from CI builds with the configuration above.

### Supported Boards

| Board   | Chip Family |
| ------- | ----------- |
| tl5218x | TL521X      |
| tl3238x | TL323X      |
| tl7218x | TL721X      |
| tl5238x | TL523X      |

***

### TL322X (tl3228x)

📈 **Resource Usage Details**

| Sample                                    | RAMILM                     | ROM                       | RAM                        |
| ----------------------------------------- | -------------------------- | ------------------------- | -------------------------- |
| **samples/basic/blinky**                  | 27936 B (5.33% of 512 KB)  | 36812 B (3.51% of 1 MB)   | 1116 B (0.85% of 128 KB)   |
| **samples/basic/button**                  | 27936 B (5.33% of 512 KB)  | 37456 B (3.57% of 1 MB)   | 1132 B (0.86% of 128 KB)   |
| **samples/basic/fade_led**                | 29984 B (5.72% of 512 KB)  | 51292 B (4.89% of 1 MB)   | 2580 B (1.97% of 128 KB)   |
| **samples/bluetooth/peripheral_ht**       | 58352 B (11.13% of 512 KB) | 214712 B (20.48% of 1 MB) | 10820 B (8.26% of 128 KB)  |
| **samples/boards/tlsr9x/gpio-kbd-matrix** | 31200 B (5.95% of 512 KB)  | 45376 B (4.33% of 1 MB)   | 2960 B (2.26% of 128 KB)   |
| **samples/drivers/adc/adc_dt**            | 28352 B (5.41% of 512 KB)  | 44384 B (4.23% of 1 MB)   | 2016 B (1.54% of 128 KB)   |
| **samples/drivers/spi_flash**             | 28208 B (5.38% of 512 KB)  | 48358 B (4.61% of 1 MB)   | 1448 B (1.10% of 128 KB)   |
| **samples/drivers/watchdog**              | 27936 B (5.33% of 512 KB)  | 45172 B (4.31% of 1 MB)   | 1220 B (0.93% of 128 KB)   |
| **samples/hello_world**                   | 27936 B (5.33% of 512 KB)  | 36288 B (3.46% of 1 MB)   | 1116 B (0.85% of 128 KB)   |
| **samples/net/openthread/cli**            | 60192 B (11.48% of 512 KB) | 404466 B (38.57% of 1 MB) | 48544 B (37.04% of 128 KB) |
| **samples/sensor/sht3xd**                 | 28048 B (5.35% of 512 KB)  | 50502 B (4.82% of 1 MB)   | 1308 B (1.00% of 128 KB)   |

***

### TL523X (tl5238x)

📈 **Resource Usage Details**

| Sample                         | ROM                     | RAM                       |
| ------------------------------ | ----------------------- | ------------------------- |
| **samples/basic/blinky**       | 24584 B (2.34% of 1 MB) | 27736 B (42.32% of 64 KB) |
| **samples/basic/button**       | 25216 B (2.40% of 1 MB) | 27752 B (42.35% of 64 KB) |
| **samples/hello_world**        | 24056 B (2.29% of 1 MB) | 27736 B (42.32% of 64 KB) |
| **tests/drivers/flash/common** | 47496 B (4.53% of 1 MB) | 33752 B (51.50% of 64 KB) |
| **tests/drivers/hwinfo/api**   | 42016 B (4.01% of 1 MB) | 30088 B (45.91% of 64 KB) |

------

### 📝 Additional Notes

- **Memory Regions:** May vary between chip variants; check individual board configurations
- **Full CI Data:** For complete resource usage information across all samples (including Bluetooth, OpenThread, and MCUBoot), refer to CI build artifacts
- **Production Optimizations:** For production builds, disable debug logging and enable appropriate optimizations to reduce RAM/ROM usage
- **Bluetooth & OpenThread:** For Bluetooth LE and OpenThread-specific resource usage, see the respective CI workflow files in `.github/workflows/`
- **Build Config:** All builds use `-DCONFIG_COMPILER_WARNINGS_AS_ERRORS=y` as in the CI pipelines, except for `tl5238x`, which is built without this flag
- **Data Scope:** Resource usage in this release covers TL322X A2 (`tl3228x`) and TL523X A0 (`tl5238x`). For TL523X, only the samples listed above are built; the other Telink samples have not been ported to TL523X yet

***

## 🔗 Resources

Made by Telink Semiconductor

- [Website](https://www.telink-semi.com/)
- [Forum](https://forum.telink-semi.cn/)
- [Documentation](https://doc.telink-semi.cn/)
- [Telink Zephyr SDK Getting Started Guide](../getting_started/index.md)
- [Zephyr v4.1.0 Release Notes](https://docs.zephyrproject.org/latest/releases/release-notes-4.1.html)
- [Zephyr v4.1.0 Migration Guide](https://github.com/zephyrproject-rtos/zephyr/blob/main/doc/releases/migration-guide-4.1.rst)
