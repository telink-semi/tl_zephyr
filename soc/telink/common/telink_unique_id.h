/*
 * Copyright (c) 2026 Telink Semiconductor
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef SOC_TELINK_COMMON_TELINK_UNIQUE_ID_H_
#define SOC_TELINK_COMMON_TELINK_UNIQUE_ID_H_

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Length of the Telink device unique identifier, in bytes. */
#define TELINK_UNIQUE_ID_LEN 16

/**
 * @brief Read the 16-byte device unique identifier from eFuse.
 *
 * The source is selected at build time with the TELINK_UNIQUE_ID_SOURCE Kconfig
 * choice (soc/telink/common/Kconfig.telink):
 *
 * - CHIP_ID:  the 16 bytes stored in the eFuse chip ID area. Default on B92
 *             and TL521X.
 * - IEEE_MAC: the 8-byte eFuse IEEE address followed by eight 0x00 bytes.
 *             Default on TL323X, whose eFuse chip ID area has no valid value.
 *
 * The identifier is used to decrypt the DAC private key during secure
 * programming and is exposed through the chip ID characteristic, so the
 * factory tool must be given exactly the same 16 bytes for the device.
 *
 * @param out     destination buffer, at least TELINK_UNIQUE_ID_LEN bytes
 * @param out_len size of @p out
 *
 * @return 0 on success, -EINVAL if @p out is too small, -ENOTSUP if the SoC has
 *         no eFuse unique ID interface, -EIO if the eFuse read failed
 */
int soc_telink_unique_id_get(uint8_t *out, size_t out_len);

/**
 * @brief Print @p len bytes of @p buf as two hexadecimal characters per byte.
 *
 * MCUboot is built with the nano cbprintf package, which ignores the field
 * width and the zero padding of "%02x"; print the two nibbles explicitly so
 * that every byte keeps two hexadecimal characters.
 */
void soc_telink_print_hex(const uint8_t *buf, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* SOC_TELINK_COMMON_TELINK_UNIQUE_ID_H_ */
