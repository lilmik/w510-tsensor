/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef W510_HWMON_H
#define W510_HWMON_H
struct device;
/* The provider owns ctx. It must outlive the devm registration, return
 * zero and a fresh package reading in millidegrees, or a negative errno.
 * Register once from probe, after the provider resources are acquired. */
typedef int (*w510_read_mc)(void *ctx, long *mc);
int w510_hwmon_register(struct device *parent, void *ctx, w510_read_mc read_mc);
#endif
