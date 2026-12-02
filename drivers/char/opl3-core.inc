/* Book386 OPL3 hardware primitives. I/O is provided by the caller. */
static void opl3_reg(unsigned int reg, unsigned char val, int slow)
{
	unsigned int port, n;
	port = OPL3_BASE + ((reg & 0x100) ? 2 : 0);
	outport_b(port, reg & 255);
	for(n = 0; n < (slow ? 6U : 2U); n++) inport_b(OPL3_BASE);
	outport_b(port + 1, val);
	for(n = 0; n < (slow ? 35U : 2U); n++) inport_b(OPL3_BASE);
}

/* Called with interrupts disabled; poll the chip's own timer, not the PIT. */
static int opl3_detect(void)
{
	unsigned int n;
	unsigned char before, after;
	if(inport_b(OPL3_BASE) == 0xff) return 0;
	opl3_reg(4, 0x60, 1);
	opl3_reg(4, 0x80, 1);
	before = inport_b(OPL3_BASE);
	if((before & 0xe0) || (before & 6) == 6) return 0;
	opl3_reg(2, 0xff, 1);
	opl3_reg(4, 0x21, 1);
	after = 0;
	for(n = 0; n < 4096; n++) {
		after = inport_b(OPL3_BASE);
		if((after & 0xe0) == 0xc0) break;
	}
	opl3_reg(4, 0x60, 1);
	opl3_reg(4, 0x80, 1);
	return (after & 0xe0) == 0xc0 && !(inport_b(OPL3_BASE) & 0xe0);
}

static int opl3_slot(unsigned int offset)
{
	return offset < 22 && (offset & 7) < 6;
}

/* No test/control/timer registers exposed; mode is owned by the kernel. */
static int opl3_valid(unsigned int reg, unsigned int val)
{
	unsigned int low = reg & 255;
	if(reg > 0x1ff) return 0;
	if(reg == 0x104) return val <= 0x3f;
	if(reg == 0xbd) return 1;
	if(reg == 8) return !(val & ~0x40U);
	if((low >= 0x20 && low <= 0x35) || (low >= 0x40 && low <= 0x55) ||
	   (low >= 0x60 && low <= 0x75) || (low >= 0x80 && low <= 0x95) ||
	   (low >= 0xe0 && low <= 0xf5)) return opl3_slot(low & 31);
	return (low >= 0xa0 && low <= 0xa8) || (low >= 0xb0 && low <= 0xb8) ||
	       (low >= 0xc0 && low <= 0xc8);
}

/* Force all operators quiet, then clear all writable synthesis state. */
static void opl3_reset_chip(void)
{
	unsigned int bank, n;
	opl3_reg(0x105, 1, 0);
	for(bank = 0; bank <= 0x100; bank += 0x100) {
		for(n = 0; n < 22; n++) if(opl3_slot(n)) opl3_reg(bank + 0x40 + n, 0x3f, 0);
		for(n = 0; n < 9; n++) opl3_reg(bank + 0xb0 + n, 0, 0);
	}
	opl3_reg(0xbd, 0, 0);
	opl3_reg(0x104, 0, 0);
	opl3_reg(8, 0, 0);
	for(bank = 0; bank <= 0x100; bank += 0x100) {
		for(n = 0; n < 22; n++) if(opl3_slot(n)) {
			opl3_reg(bank + 0x20 + n, 0, 0);
			opl3_reg(bank + 0x60 + n, 0, 0);
			opl3_reg(bank + 0x80 + n, 0x0f, 0);
			opl3_reg(bank + 0xe0 + n, 0, 0);
		}
		for(n = 0; n < 9; n++) {
			opl3_reg(bank + 0xa0 + n, 0, 0);
			opl3_reg(bank + 0xc0 + n, 0, 0);
		}
	}
}
