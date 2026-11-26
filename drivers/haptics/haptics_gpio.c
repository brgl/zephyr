/*
 * SPDX-FileCopyrightText: Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT gpio_vibrator

#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/haptics.h>
#include <zephyr/drivers/regulator.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(haptics_gpio, CONFIG_HAPTICS_LOG_LEVEL);

#define HAPTICS_GPIO_ANY_VCC DT_ANY_INST_HAS_PROP_STATUS_OKAY(vcc_supply)

struct haptics_gpio_config {
	struct gpio_dt_spec enable;
	const struct device *vcc;
};

static bool haptics_gpio_has_vcc(const struct haptics_gpio_config *config)
{
	return HAPTICS_GPIO_ANY_VCC && (config->vcc != NULL);
}

struct haptics_gpio_data {
	struct k_mutex lock;
	bool active;
};

static int haptics_gpio_select_source(const struct device *dev, const enum haptics_source src,
				      const union haptics_config *const cfg)
{
	ARG_UNUSED(dev);
	ARG_UNUSED(src);
	ARG_UNUSED(cfg);

	/* The motor only runs at the level set by its supply. */
	return -ENOTSUP;
}

static int haptics_gpio_start_output(const struct device *dev)
{
	const struct haptics_gpio_config *config = dev->config;
	struct haptics_gpio_data *data = dev->data;
	int ret = 0;

	k_mutex_lock(&data->lock, K_FOREVER);

	if (data->active) {
		goto unlock;
	}

	if (haptics_gpio_has_vcc(config)) {
		ret = regulator_enable(config->vcc);
		if (ret < 0) {
			LOG_ERR("Failed to enable supply: %d", ret);
			goto unlock;
		}
	}

	ret = gpio_pin_set_dt(&config->enable, 1);
	if (ret < 0) {
		LOG_ERR("Failed to start motor: %d", ret);
		if (haptics_gpio_has_vcc(config)) {
			(void)regulator_disable(config->vcc);
		}
		goto unlock;
	}

	data->active = true;

unlock:
	k_mutex_unlock(&data->lock);

	return ret;
}

static int haptics_gpio_stop_output(const struct device *dev)
{
	const struct haptics_gpio_config *config = dev->config;
	struct haptics_gpio_data *data = dev->data;
	int ret = 0;

	k_mutex_lock(&data->lock, K_FOREVER);

	if (!data->active) {
		goto unlock;
	}

	ret = gpio_pin_set_dt(&config->enable, 0);
	if (ret < 0) {
		LOG_ERR("Failed to stop motor: %d", ret);
		goto unlock;
	}

	data->active = false;

	if (haptics_gpio_has_vcc(config)) {
		ret = regulator_disable(config->vcc);
		if (ret < 0) {
			LOG_ERR("Failed to disable supply: %d", ret);
		}
	}

unlock:
	k_mutex_unlock(&data->lock);

	return ret;
}

static int haptics_gpio_init(const struct device *dev)
{
	const struct haptics_gpio_config *config = dev->config;
	struct haptics_gpio_data *data = dev->data;

	k_mutex_init(&data->lock);

	if (!gpio_is_ready_dt(&config->enable)) {
		LOG_ERR_DEVICE_NOT_READY(config->enable.port);
		return -ENODEV;
	}

	if (haptics_gpio_has_vcc(config) && !device_is_ready(config->vcc)) {
		LOG_ERR_DEVICE_NOT_READY(config->vcc);
		return -ENODEV;
	}

	return gpio_pin_configure_dt(&config->enable, GPIO_OUTPUT_INACTIVE);
}

static DEVICE_API(haptics, haptics_gpio_api) = {
	.select_source = haptics_gpio_select_source,
	.start_output = haptics_gpio_start_output,
	.stop_output = haptics_gpio_stop_output,
};

#define HAPTICS_GPIO_DEFINE(inst)                                                                  \
	static const struct haptics_gpio_config haptics_gpio_config_##inst = {                     \
		.enable = GPIO_DT_SPEC_INST_GET(inst, enable_gpios),                               \
		.vcc = COND_CODE_1(DT_INST_NODE_HAS_PROP(inst, vcc_supply),                        \
				   (DEVICE_DT_GET(DT_INST_PHANDLE(inst, vcc_supply))),             \
				   (NULL)),                                                        \
	};                                                                                         \
                                                                                                   \
	static struct haptics_gpio_data haptics_gpio_data_##inst;                                  \
                                                                                                   \
	DEVICE_DT_INST_DEFINE(inst, haptics_gpio_init, NULL, &haptics_gpio_data_##inst,            \
			      &haptics_gpio_config_##inst, POST_KERNEL,                            \
			      CONFIG_HAPTICS_INIT_PRIORITY, &haptics_gpio_api);

DT_INST_FOREACH_STATUS_OKAY(HAPTICS_GPIO_DEFINE)
