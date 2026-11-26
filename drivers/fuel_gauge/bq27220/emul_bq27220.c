/*
 * SPDX-FileCopyrightText: Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 *
 * Emulator for the BQ27220 fuel gauge
 */

#define DT_DRV_COMPAT ti_bq27220

#include <string.h>

#include <zephyr/device.h>
#include <zephyr/drivers/emul.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/i2c_emul.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/byteorder.h>

#include "bq27220.h"
#include "emul_bq27220.h"

LOG_MODULE_REGISTER(EMUL_BQ27220, CONFIG_FUEL_GAUGE_LOG_LEVEL);

struct bq27220_emul_data {
	uint8_t regs[BQ27220_NUM_REGS];
	uint16_t device_number;
	/* Reads of the response that still return the previous one */
	unsigned int subcmd_delay;
	unsigned int subcmd_pending;
	/* Subcommand being written, the registers hold the response of the previous one */
	uint16_t subcmd;
};

static void bq27220_emul_reset(const struct emul *target)
{
	struct bq27220_emul_data *data = target->data;

	memset(data->regs, 0, sizeof(data->regs));
	data->device_number = BQ27220_DEVICE_NUMBER;
	data->subcmd_delay = 0;
	data->subcmd_pending = 0;
}

void bq27220_emul_set_reg16(const struct emul *target, uint8_t cmd, uint16_t val)
{
	struct bq27220_emul_data *data = target->data;

	__ASSERT_NO_MSG(cmd < BQ27220_NUM_REGS - 1);
	sys_put_le16(val, &data->regs[cmd]);
}

uint16_t bq27220_emul_get_reg16(const struct emul *target, uint8_t cmd)
{
	struct bq27220_emul_data *data = target->data;

	__ASSERT_NO_MSG(cmd < BQ27220_NUM_REGS - 1);

	return sys_get_le16(&data->regs[cmd]);
}

void bq27220_emul_set_device_number(const struct emul *target, uint16_t device_number)
{
	struct bq27220_emul_data *data = target->data;

	data->device_number = device_number;
}

void bq27220_emul_set_subcmd_delay(const struct emul *target, unsigned int reads)
{
	struct bq27220_emul_data *data = target->data;

	data->subcmd_delay = reads;
}

static bool bq27220_emul_is_writable(uint8_t cmd)
{
	switch (cmd) {
	case BQ27220_CONTROL:
	case BQ27220_CONTROL + 1:
	case BQ27220_AT_RATE:
	case BQ27220_AT_RATE + 1:
	case BQ27220_MAC:
	case BQ27220_MAC + 1:
		return true;
	default:
		return false;
	}
}

static void bq27220_emul_run_subcmd(struct bq27220_emul_data *data)
{
	const uint16_t subcmd = data->subcmd;

	sys_put_le16(subcmd, &data->regs[BQ27220_MAC]);

	switch (subcmd) {
	case BQ27220_SUBCMD_DEVICE_NUMBER:
		sys_put_le16(data->device_number, &data->regs[BQ27220_MAC_DATA]);
		break;
	default:
		LOG_WRN("Subcommand 0x%04x is not emulated", subcmd);
		break;
	}
}

static int bq27220_emul_transfer_i2c(const struct emul *target, struct i2c_msg *msgs, int num_msgs,
				     int addr)
{
	struct bq27220_emul_data *data = target->data;

	ARG_UNUSED(addr);
	__ASSERT_NO_MSG(msgs != NULL && num_msgs > 0);
	i2c_dump_msgs_rw(target->dev, msgs, num_msgs, addr, false);

	if ((msgs[0].flags & I2C_MSG_READ) != 0U || msgs[0].len < 1U) {
		LOG_ERR("The first message must write the command code");
		return -EIO;
	}

	const uint8_t cmd = msgs[0].buf[0];

	if (num_msgs == 1) {
		/* Above 100 kHz the gauge only takes one data byte per write */
		if (msgs[0].len != 2U) {
			LOG_ERR("A write must be the command code and one data byte");
			return -EIO;
		}

		if (!bq27220_emul_is_writable(cmd)) {
			LOG_ERR("Write to read-only or unknown command 0x%02x", cmd);
			return -EIO;
		}

		if (cmd == BQ27220_MAC) {
			data->subcmd = (data->subcmd & 0xFF00U) | msgs[0].buf[1];
			return 0;
		}

		/* A subcommand runs once both of its bytes have been written */
		if (cmd == BQ27220_MAC + 1) {
			data->subcmd = (data->subcmd & 0x00FFU) | ((uint16_t)msgs[0].buf[1] << 8);
			data->subcmd_pending = data->subcmd_delay;
			if (data->subcmd_pending == 0U) {
				bq27220_emul_run_subcmd(data);
			}
			return 0;
		}

		data->regs[cmd] = msgs[0].buf[1];

		return 0;
	}

	if (num_msgs == 2 && (msgs[1].flags & I2C_MSG_READ) != 0U) {
		if (cmd + msgs[1].len > BQ27220_NUM_REGS) {
			LOG_ERR("Read of %u bytes from 0x%02x is out of range", msgs[1].len, cmd);
			return -EIO;
		}

		memcpy(msgs[1].buf, &data->regs[cmd], msgs[1].len);

		if (cmd == BQ27220_MAC && data->subcmd_pending > 0U) {
			if (--data->subcmd_pending == 0U) {
				bq27220_emul_run_subcmd(data);
			}
		}

		return 0;
	}

	LOG_ERR("Unsupported transfer of %d messages", num_msgs);

	return -EIO;
}

static const struct i2c_emul_api bq27220_emul_api_i2c = {
	.transfer = bq27220_emul_transfer_i2c,
};

#ifdef CONFIG_ZTEST
#include <zephyr/ztest.h>

#define BQ27220_EMUL_RESET(inst) bq27220_emul_reset(EMUL_DT_GET(DT_DRV_INST(inst)));

static void bq27220_emul_reset_rule_after(const struct ztest_unit_test *test, void *data)
{
	ARG_UNUSED(test);
	ARG_UNUSED(data);

	DT_INST_FOREACH_STATUS_OKAY(BQ27220_EMUL_RESET)
}
ZTEST_RULE(bq27220_emul_reset, NULL, bq27220_emul_reset_rule_after);
#endif /* CONFIG_ZTEST */

static int bq27220_emul_init(const struct emul *target, const struct device *parent)
{
	ARG_UNUSED(parent);
	bq27220_emul_reset(target);

	return 0;
}

#define BQ27220_EMUL_DEFINE(inst)                                                                  \
	static struct bq27220_emul_data bq27220_emul_data_##inst;                                  \
	EMUL_DT_INST_DEFINE(inst, bq27220_emul_init, &bq27220_emul_data_##inst, NULL,              \
			    &bq27220_emul_api_i2c, NULL)

DT_INST_FOREACH_STATUS_OKAY(BQ27220_EMUL_DEFINE)
