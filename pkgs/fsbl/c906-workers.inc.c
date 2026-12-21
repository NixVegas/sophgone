/*
 * C906 cores that Linux on the ARM core starts through remoteproc. Linux cannot
 * reach the registers that hold a core's start address, so BL2 sets it and
 * leaves the core in reset, or starts the C906L on a program from the fip.
 * Bits used:
 *
 *   WORKERS_RESET  bit 5 releases the main C906, bit 6 the C906L
 *   WORKERS_CTRL   bit 12 is set with the main C906's start address, bit 13
 *                  with the C906L's
 */
#define WORKERS_RST_BASE		0x03003000UL
#define WORKERS_RESET			(WORKERS_RST_BASE + 0x24)
#define WORKERS_RESET_C906_BIT		5
#define WORKERS_RESET_C906L_BIT		6

#define WORKERS_SEC_SYS_BASE		0x020b0000UL
#define WORKERS_CTRL			(WORKERS_SEC_SYS_BASE + 0x04)
#define WORKERS_C906_VECTOR_LO		(WORKERS_SEC_SYS_BASE + 0x18)
#define WORKERS_C906_VECTOR_HI		(WORKERS_SEC_SYS_BASE + 0x1c)
#define WORKERS_C906L_VECTOR_LO		(WORKERS_SEC_SYS_BASE + 0x20)
#define WORKERS_C906L_VECTOR_HI		(WORKERS_SEC_SYS_BASE + 0x24)
#define WORKERS_CTRL_C906_BIT		12
#define WORKERS_CTRL_C906L_BIT		13

/* load_rest() calls this after sys_pll_init(). A running core is left alone. */
static inline void hold_c906(uint32_t address)
{
	if (mmio_read_32(WORKERS_RESET) & (1U << WORKERS_RESET_C906_BIT))
		return;
	mmio_write_32(WORKERS_C906_VECTOR_LO, address);
	mmio_write_32(WORKERS_C906_VECTOR_HI, 0);
	mmio_setbits_32(WORKERS_CTRL, 1U << WORKERS_CTRL_C906_BIT);
}

/*
 * load_rest() calls this where the vendor loads the BLCP_2ND slot, which it would
 * start the C906L on: the core is held instead, to start at the start of its region.
 */
static inline int hold_c906l(void)
{
	mmio_clrbits_32(WORKERS_RESET, 1U << WORKERS_RESET_C906L_BIT);
	mmio_write_32(WORKERS_C906L_VECTOR_LO, CVIMMAP_FSBL_C906L_START_ADDR);
	mmio_write_32(WORKERS_C906L_VECTOR_HI, 0);
	mmio_setbits_32(WORKERS_CTRL, 1U << WORKERS_CTRL_C906L_BIT);
	return 0;
}

/*
 * With littleCoreImage the fip's BLCP_2ND slot ends in a program for the C906L, the
 * program's size and WORKERS_IMAGE_MAGIC. load_rest() calls this once load_blcp_2nd() has
 * loaded and checked the slot: the program goes to the start of the C906L's region and
 * the core is released, so it runs before Linux.
 */
#define WORKERS_IMAGE_MAGIC		0x314c3943	/* C9L1 */

static inline int start_c906l_image(void)
{
	uintptr_t base = CVIMMAP_FSBL_C906L_START_ADDR;
	const uint8_t *end = (const uint8_t *)(uintptr_t)fip_param2.blcp_2nd_runaddr +
			     fip_param2.blcp_2nd_size;
	uint32_t tail[2];

	/* As the vendor code, nothing is started on a UART download. */
	if (p_rom_api_get_boot_src() == BOOT_SRC_UART || !fip_param2.blcp_2nd_runaddr ||
	    fip_param2.blcp_2nd_size < sizeof(tail))
		return 0;
	memcpy(tail, end - sizeof(tail), sizeof(tail));
	if (tail[1] != WORKERS_IMAGE_MAGIC || !tail[0] ||
	    tail[0] > fip_param2.blcp_2nd_size - sizeof(tail)) {
		NOTICE("No C906L program in BLCP_2ND.\n");
		return 0;
	}
	memcpy((void *)base, end - sizeof(tail) - tail[0], tail[0]);
	flush_dcache_range(base, tail[0]);
	reset_c906l(base);
	return 0;
}
