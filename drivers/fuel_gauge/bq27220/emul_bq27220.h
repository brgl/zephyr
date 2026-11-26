/*
 * SPDX-FileCopyrightText: Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef ZEPHYR_DRIVERS_FUEL_GAUGE_BQ27220_EMUL_BQ27220_H_
#define ZEPHYR_DRIVERS_FUEL_GAUGE_BQ27220_EMUL_BQ27220_H_

#include <stdint.h>

#include <zephyr/drivers/emul.h>

/**
 * @brief Set the value of an emulated standard command, including the read-only ones.
 *
 * @param target Emulator of the BQ27220
 * @param cmd Command code of the low byte
 * @param val 16-bit value
 */
void bq27220_emul_set_reg16(const struct emul *target, uint8_t cmd, uint16_t val);

/**
 * @brief Get the value of an emulated standard command.
 *
 * @param target Emulator of the BQ27220
 * @param cmd Command code of the low byte
 *
 * @return 16-bit value
 */
uint16_t bq27220_emul_get_reg16(const struct emul *target, uint8_t cmd);

/**
 * @brief Set the value returned by the DEVICE_NUMBER subcommand.
 *
 * @param target Emulator of the BQ27220
 * @param device_number Device number
 */
void bq27220_emul_set_device_number(const struct emul *target, uint16_t device_number);

/**
 * @brief Delay the execution of the next subcommands.
 *
 * The response of the previous subcommand is returned by the given number of reads of
 * ManufacturerAccessControl() after a subcommand is written, then the subcommand runs.
 *
 * @param target Emulator of the BQ27220
 * @param reads Number of reads before a subcommand runs, 0 to run it immediately
 */
void bq27220_emul_set_subcmd_delay(const struct emul *target, unsigned int reads);

#endif /* ZEPHYR_DRIVERS_FUEL_GAUGE_BQ27220_EMUL_BQ27220_H_ */
