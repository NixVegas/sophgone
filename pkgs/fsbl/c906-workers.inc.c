/*
 * C906 cores that Linux on the ARM core starts through remoteproc. Linux cannot
 * reach the registers that hold a core's start address, so BL2 sets it and
 * leaves the core in reset. Bits used:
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
 * Takes load_blcp_2nd()'s place in load_rest(): the C906L's program comes from
 * Linux, not from the fip, and goes to the start of the core's region.
 */
static inline int hold_c906l(void)
{
	mmio_clrbits_32(WORKERS_RESET, 1U << WORKERS_RESET_C906L_BIT);
	mmio_write_32(WORKERS_C906L_VECTOR_LO, CVIMMAP_FSBL_C906L_START_ADDR);
	mmio_write_32(WORKERS_C906L_VECTOR_HI, 0);
	mmio_setbits_32(WORKERS_CTRL, 1U << WORKERS_CTRL_C906L_BIT);
	return 0;
}
