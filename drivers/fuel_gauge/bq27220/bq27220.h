/*
 * SPDX-FileCopyrightText: Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef ZEPHYR_DRIVERS_FUEL_GAUGE_BQ27220_BQ27220_H_
#define ZEPHYR_DRIVERS_FUEL_GAUGE_BQ27220_BQ27220_H_

#include <zephyr/sys/util.h>

/* Standard commands, each one is a 16-bit little-endian value (SLUUBD4A, table 2-1) */
#define BQ27220_CONTROL               0x00
#define BQ27220_AT_RATE               0x02
#define BQ27220_AT_RATE_TIME_TO_EMPTY 0x04
#define BQ27220_TEMPERATURE           0x06
#define BQ27220_VOLTAGE               0x08
#define BQ27220_BATTERY_STATUS        0x0A
#define BQ27220_CURRENT               0x0C
#define BQ27220_REMAINING_CAPACITY    0x10
#define BQ27220_FULL_CHARGE_CAPACITY  0x12
#define BQ27220_AVERAGE_CURRENT       0x14
#define BQ27220_TIME_TO_EMPTY         0x16
#define BQ27220_TIME_TO_FULL          0x18
#define BQ27220_CYCLE_COUNT           0x2A
#define BQ27220_STATE_OF_CHARGE       0x2C
#define BQ27220_STATE_OF_HEALTH       0x2E
#define BQ27220_CHARGING_VOLTAGE      0x30
#define BQ27220_CHARGING_CURRENT      0x32
#define BQ27220_OPERATION_STATUS      0x3A
#define BQ27220_DESIGN_CAPACITY       0x3C
#define BQ27220_MAC                   0x3E
#define BQ27220_MAC_DATA              0x40

/* Highest command code used by the driver, plus the size of its value */
#define BQ27220_NUM_REGS 0x80

/* BatteryStatus() bits */
#define BQ27220_BATTERY_STATUS_BATTPRES BIT(3)

/* Control() subcommands */
#define BQ27220_SUBCMD_DEVICE_NUMBER 0x0001

/* Value returned by DEVICE_NUMBER */
#define BQ27220_DEVICE_NUMBER 0x0220

#endif /* ZEPHYR_DRIVERS_FUEL_GAUGE_BQ27220_BQ27220_H_ */
