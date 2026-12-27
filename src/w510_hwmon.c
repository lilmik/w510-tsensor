// SPDX-License-Identifier: GPL-2.0-only
#include <linux/device.h>
#include <linux/dmi.h>
#include <linux/hwmon.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include "w510_hwmon.h"

struct w510_sensor {
	struct mutex lock;
	w510_read_mc read_mc;
	void *ctx;
};

static int w510_sample(struct w510_sensor *s, long *out)
{
	long mc = LONG_MIN;
	int ret;

	mutex_lock(&s->lock);
	ret = s->read_mc(s->ctx, &mc);
	mutex_unlock(&s->lock);
	if (ret)
		return ret < 0 ? ret : -EIO;
	/* Broad sanity check only, not a calibration or trip point. */
	if (mc < -50000 || mc > 160000)
		return -ERANGE;
	*out = mc;
	return 0;
}

static umode_t w510_visible(const void *data, enum hwmon_sensor_types type,
			    u32 attr, int channel)
{
	if (type != hwmon_temp || channel)
		return 0;
	return attr == hwmon_temp_input || attr == hwmon_temp_label ? 0444 : 0;
}

static int w510_read(struct device *dev, enum hwmon_sensor_types type,
		     u32 attr, int channel, long *val)
{
	if (type != hwmon_temp || channel || attr != hwmon_temp_input)
		return -EOPNOTSUPP;
	return w510_sample(dev_get_drvdata(dev), val);
}

static int w510_label(struct device *dev, enum hwmon_sensor_types type,
		      u32 attr, int channel, const char **str)
{
	if (type != hwmon_temp || channel || attr != hwmon_temp_label)
		return -EOPNOTSUPP;
	*str = "Package id 0";
	return 0;
}

static const struct hwmon_ops w510_ops = {
	.is_visible = w510_visible,
	.read = w510_read,
	.read_string = w510_label,
};
static const struct hwmon_channel_info * const w510_channels[] = {
	HWMON_CHANNEL_INFO(temp, HWMON_T_INPUT | HWMON_T_LABEL),
	NULL
};
static const struct hwmon_chip_info w510_chip = {
	.ops = &w510_ops,
	.info = w510_channels,
};

int w510_hwmon_register(struct device *parent, void *ctx, w510_read_mc read_mc)
{
	struct w510_sensor *s;
	struct device *hwmon;
	long initial;
	int ret;

	if (!parent || !read_mc)
		return -EINVAL;
	if (!dmi_match(DMI_PRODUCT_NAME, "HUAWEIPGU-WBY0") ||
	    !dmi_match(DMI_BOARD_NAME, "HUAWEIPGU-WBY0-PCB"))
		return -ENODEV;
	s = devm_kzalloc(parent, sizeof(*s), GFP_KERNEL);
	if (!s)
		return -ENOMEM;
	mutex_init(&s->lock);
	s->ctx = ctx;
	s->read_mc = read_mc;
	ret = w510_sample(s, &initial);
	if (ret)
		return ret;
	hwmon = devm_hwmon_device_register_with_info(parent, "w510_cpu", s,
						    &w510_chip, NULL);
	return PTR_ERR_OR_ZERO(hwmon);
}
