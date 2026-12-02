#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../opl3.h"
static unsigned char regs[512], status, latch[2];
static int mode, running, reads, writes;
static unsigned char inport_b(unsigned int p)
{
    assert(p == OPL3_BASE);
    if(mode == 0) return 255;
    if(mode == 2) return 6;
    if(running && ++reads >= 50 && mode == 1) status = 0xc0;
    return status;
}
static void outport_b(unsigned int p, unsigned char v)
{
    unsigned int bank = (p - OPL3_BASE) / 2, r;
    assert(p >= OPL3_BASE && p <= OPL3_BASE + 3);
    if(!(p & 1)) { latch[bank] = v; return; }
    r = bank * 256 + latch[bank]; regs[r] = v; writes++;
    if(r == 4) { if(v == 0x21) { running = 1; reads = 0; } else { running = 0; status = 0; } }
}
#include "../opl3-core.inc"
int main(void)
{
    int b, n;
    assert(!opl3_detect() && !writes);
    mode = 2; assert(!opl3_detect());
    mode = 3; assert(!opl3_detect() && !running);
    mode = 1; assert(opl3_detect() && !running && !status);
    memset(regs, 255, sizeof regs); opl3_reset_chip();
    assert(regs[0x105] == 1 && regs[0x104] == 0 && regs[0xbd] == 0);
    for(b=0;b<512;b+=256) {
        for(n=0;n<9;n++) assert(!regs[b+0xb0+n] && !regs[b+0xc0+n]);
        for(n=0;n<22;n++) if(opl3_slot(n)) assert(regs[b+0x40+n] == 63);
    }
    assert(opl3_valid(0x1a8, 0xff) && opl3_valid(0x1f5, 7));
    assert(opl3_valid(0x104, 63) && !opl3_valid(0x104, 64));
    assert(!opl3_valid(4, 0x21) && !opl3_valid(0x105, 0));
    assert(!opl3_valid(0xff, 0) && !opl3_valid(0x126, 0) && !opl3_valid(0x200, 0));
    opl3_reg(0x1b8, 0x31, 0); assert(regs[0x1b8] == 0x31 && !regs[0xb8]);
    puts("PASS: probe, absent/OPL2/timeout rejection, timer cleanup, two-bank reset and register validation");
    return 0;
}
