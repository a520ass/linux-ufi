// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2026 Navid Ghahremani <ghahramani.navid@gmail.com>
 */

#include <asm/barrier.h>
#include <asm/mach/arch.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/printk.h>

/*
 * Route PCIe DMA through the Cortex-A9 Accelerator Coherency Port so the
 * masters snoop the CPU caches. Out of reset the window is off, forcing
 * every mt76 map/unmap through cache maintenance under the global L2C lock.
 * A board opts in with a "zte,zx279128s-acp" node plus "dma-coherent" on
 * its PCIe controllers; coherent without the window would corrupt memory.
 */
static const struct {
	u32 off, val;
} zx279128s_acp_seq[] __initconst = {
	{ 0x80, 0x40000001 },
	{ 0x84, 0xbfffffff },
	{ 0x88, 0x1f0f1f0f },
	{ 0x78, 0x1f0f1f0f },
	{ 0x00, 0x0d000000 },
};

static int __init zx279128s_acp_init(void)
{
	struct device_node *np, *pcie;
	void __iomem *base;
	bool coherent = false;
	int i;

	for_each_compatible_node(pcie, NULL, "zte,zx279128s-pcie")
		if (of_property_read_bool(pcie, "dma-coherent"))
			coherent = true;

	np = of_find_compatible_node(NULL, NULL, "zte,zx279128s-acp");
	if (!np) {
		if (!coherent)
			return 0;
		panic("zx279128s: PCIe is dma-coherent but the ACP node is missing\n");
	}

	base = of_iomap(np, 0);
	of_node_put(np);
	if (!base)
		panic("zx279128s: cannot map the ACP window\n");

	for (i = 0; i < ARRAY_SIZE(zx279128s_acp_seq); i++)
		writel(zx279128s_acp_seq[i].val, base + zx279128s_acp_seq[i].off);
	dsb(st);
	iounmap(base);

	pr_info("zx279128s: ACP window on, PCIe DMA is cache-coherent\n");
	return 0;
}
postcore_initcall(zx279128s_acp_init);

static const char *const zx279128s_dt_compat[] __initconst = {
	"zte,zx279128s",
	NULL,
};

DT_MACHINE_START(ZX279128S, "ZTE zx279128s (Device Tree)")
	.dt_compat	= zx279128s_dt_compat,
	/* Keep the L2 cache setup of the boot loader and the device tree */
	.l2c_aux_val	= 0,
	.l2c_aux_mask	= ~0,
MACHINE_END
