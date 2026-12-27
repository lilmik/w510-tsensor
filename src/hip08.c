// SPDX-License-Identifier: GPL-2.0-only
/* W510 HIP08 experimental sensor backend. Firmware owns initialization. */
#include <linux/dmi.h>
#include <linux/io.h>
#include <linux/ioport.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <asm/cputype.h>
#include "w510_hwmon.h"
#include "hip08_temp.h"

static bool allow_mmio;
module_param(allow_mmio, bool, 0400);
MODULE_PARM_DESC(allow_mmio, "Opt in only after confirming nonsecure MMIO access on this board");

struct hip08_sensor {
	void __iomem *b, *a;
	u32 bt, at;
};

static int read_package(void *ctx, long *mc)
{
	struct hip08_sensor *s = ctx;
	u32 b = readl(s->b);
	u32 a = readl(s->a);

	return w510_package(b, a, s->bt, s->at, mc);
}

static void __iomem *map_sensor(struct device *dev, resource_size_t addr,
			       resource_size_t size)
{
	struct resource r = DEFINE_RES_MEM_NAMED(addr, size, "w510-tsensor");

	if (region_intersects(addr, size, IORESOURCE_SYSTEM_RAM, IORES_DESC_NONE)
	    != REGION_DISJOINT)
		return ERR_PTR(-EBUSY);
	return devm_ioremap_resource(dev, &r);
}

static int hip08_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct hip08_sensor *s;
	void __iomem *trim;

	s = devm_kzalloc(dev, sizeof(*s), GFP_KERNEL);
	if (!s)
		return -ENOMEM;

	s->b = map_sensor(dev, W510_B_DATA, sizeof(u32));
	if (IS_ERR(s->b))
		return PTR_ERR(s->b);
	s->a = map_sensor(dev, W510_A_DATA, sizeof(u32));
	if (IS_ERR(s->a))
		return PTR_ERR(s->a);
	trim = map_sensor(dev, W510_A_TRIM, 2 * sizeof(u32));
	if (IS_ERR(trim))
		return PTR_ERR(trim);

	/* Never start conversions, acknowledge interrupts or change thresholds. */
	s->bt = readl(trim + (W510_B_TRIM - W510_A_TRIM));
	s->at = readl(trim);
	return w510_hwmon_register(dev, s, read_package);
}

static struct platform_device *board;
static struct platform_driver hip08_driver = {
	.driver = {
		.name = "w510-tsensor",
		.suppress_bind_attrs = true,
	},
};

static int __init hip08_init(void)
{
	int err;

	if (!allow_mmio)
		return -EPERM;
	if (!dmi_match(DMI_PRODUCT_NAME, "HUAWEIPGU-WBY0") ||
	    !dmi_match(DMI_BOARD_NAME, "HUAWEIPGU-WBY0-PCB") ||
	    !dmi_match(DMI_PRODUCT_VERSION, "D1070") ||
	    !dmi_match(DMI_BIOS_VERSION, "1.11") ||
	    read_cpuid_id() != 0x481fd010)
		return -ENODEV;
	board = platform_device_register_simple("w510-tsensor", -1, NULL, 0);
	if (IS_ERR(board))
		return PTR_ERR(board);
	err = platform_driver_probe(&hip08_driver, hip08_probe);
	if (err)
		platform_device_unregister(board);
	return err;
}

static void __exit hip08_exit(void)
{
	platform_driver_unregister(&hip08_driver);
	platform_device_unregister(board);
}
module_init(hip08_init);
module_exit(hip08_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Experimental W510 HIP08 read-only CPU temperature");
MODULE_VERSION("0.3.0");
