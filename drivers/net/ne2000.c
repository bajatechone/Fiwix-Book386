/* Experimental RTL8019AS v0.2.0 driver for Fiwix (ISA PnP + DP8390).
 * SPDX-License-Identifier: MIT
 * Written for the Fiwix 1.8 networking API; no Linux driver code used.
 */
#include <fiwix/config.h>
#if defined(CONFIG_NET) && defined(CONFIG_NE2000)
#include <fiwix/netdevice.h>
#include <fiwix/irq.h>
#include <fiwix/pic.h>
#include <fiwix/mm.h>
#include <fiwix/errno.h>
#include <fiwix/stdio.h>
#include <fiwix/string.h>
#include <lwip/netif.h>
#include <lwip/tcpip.h>
#include <lwip/etharp.h>
#include <lwip/prot/ethernet.h>
#include "lwip.h"

/* A fixed address/IRQ may still be supplied for debugging. By default,
 * probe conventional legacy ISA ports and detect the actual interrupt.
 * RTL8019AS-specific PnP activation is supported below.
 */
static unsigned int ne_io;
static int ne_irqno;
static const unsigned short probe_ports[] = {
#ifdef NE2000_IO
    NE2000_IO,
#else
    0x300, 0x320, 0x340, 0x360, 0x280, 0x2a0, 0x240, 0x260,
    0x2c0, 0x2e0, 0x380, 0x3a0, 0x200, 0x220, 0x3c0, 0x3e0,
#endif
    0
};

/* DP8390 page-zero register offsets (write names). */
#define CR 0x00
#define PSTART 0x01
#define PSTOP 0x02
#define BNRY 0x03
#define TPSR 0x04
#define TBCR0 0x05
#define TBCR1 0x06
#define ISR 0x07
#define RSAR0 0x08
#define RSAR1 0x09
#define RBCR0 0x0a
#define RBCR1 0x0b
#define RCR 0x0c
#define TCR 0x0d
#define DCR 0x0e
#define IMR 0x0f
#define NE_DATA 0x10
#define RESET 0x1f
#define STOP 0x21
#define START 0x22
#define PAGE1 0x40
#define TXP 0x04
#define PRX 0x01
#define PTX 0x02
#define RXE 0x04
#define TXE 0x08
#define OVW 0x10
#define CNT 0x20
#define RDC 0x40
#define RST 0x80
#define IRQ_MASK (PRX | PTX | RXE | TXE | OVW | CNT)
#define TX_PAGE 0x40
#define RX_FIRST 0x46
#define RX_END rtl_ring_end
#define MAX_FRAME 1514
#define MIN_FRAME 60
#define POLLS 20000
#define QEMU_NE2000_IO 0x300

static struct netdevice *device;
static int active;
static unsigned char rxbuf[MAX_FRAME], txbuf[MAX_FRAME];
static void ne_irq(int, struct sigcontext *);
static void ne_bh(struct sigcontext *);
static struct interrupt ne_interrupt = {0, NULL, ne_irq, NULL};
static struct bh ne_bottom = {0, ne_bh, NULL};

static unsigned char rd(int reg)
{
    return inport_b(ne_io + reg);
}
static void wr(int reg, unsigned char value)
{
    outport_b(ne_io + reg, value);
}
/* RTL8019AS ISA configuration (datasheet sections 5.1.2.2, 6.1-6.3).
 * The Realtek-specific key also reaches jumperless cards. We never reset
 * all PnP cards or write their EEPROM. Only RTL8019 is configured.
 */
#define PNP_ADDR 0x279
#define PNP_WRITE 0xa79
static unsigned int pnp_read_port = 0x273;
static int rtl_word = 1;
static int rtl_ring_end = 0x80;
static int rtl_irq_hint = -1;
static int rtl_pnp_selected;
static const unsigned char rtl_key[32] = {
    0xda,0x6d,0x36,0x1b,0x8d,0x46,0x23,0x91,
    0x48,0xa4,0xd2,0x69,0x34,0x9a,0x4d,0x26,
    0x13,0x89,0x44,0xa2,0x51,0x28,0x94,0xca,
    0x65,0x32,0x19,0x0c,0x86,0x43,0xa1,0x50
};
static void pnp_delay(void)
{
    int i;
    /* ISA I/O delay; port 80h reads avoid changing the POST display. */
    for(i = 0; i < 400; i++) (void)inport_b(0x80);
}
static void pnp_write(int reg, int value)
{
    outport_b(PNP_ADDR, reg);
    outport_b(PNP_WRITE, value);
}
static int pnp_read(int reg)
{
    outport_b(PNP_ADDR, reg);
    return inport_b(pnp_read_port);
}
static void pnp_key(int realtek)
{
    int i, key;
    outport_b(PNP_ADDR, 0);
    outport_b(PNP_ADDR, 0);
    key = 0x6a;
    for(i = 0; i < 32; i++) {
        outport_b(PNP_ADDR, realtek ? rtl_key[i] : key);
        key = (key >> 1) | (((key ^ (key >> 1)) & 1) << 7);
    }
}
static int rtl_pnp_id(unsigned char *id)
{
    return id[0] == 0x4a && id[1] == 0x8c &&
        id[2] == 0x80 && id[3] == 0x19;
}
static int pnp_resource_byte(void)
{
    int i, s;
    for(i = 0; i < 100; i++) {
        s = pnp_read(5);
        if(s != 0xff && (s & 1)) return pnp_read(4);
    }
    return -1;
}
static int pnp_serial(unsigned char *id)
{
    int i, a, b, bit, checksum, any;
    checksum = 0x6a;
    any = 0;
    memset_b(id, 0, 9);
    outport_b(PNP_ADDR, 1);
    pnp_delay(); pnp_delay();
    for(i = 0; i < 72; i++) {
        a = inport_b(pnp_read_port);
        pnp_delay();
        b = inport_b(pnp_read_port);
        pnp_delay();
        bit = a == 0x55 && b == 0xaa;
        if(bit) { id[i >> 3] |= 1 << (i & 7); any = 1; }
        if(i < 64) checksum = (checksum >> 1) |
            (((checksum ^ (checksum >> 1) ^ bit) & 1) << 7);
    }
    return any && checksum == id[8];
}
static int port_free(unsigned int base)
{
    int i;
    if(base < 0x220 || base > 0x3e0 || (base & 31)) return 0;
    /* Reject common legacy ranges: sound, LPT, floppy, serial, VGA. */
    if(base == 0x220 || base == 0x260 || base >= 0x3a0) return 0;
    for(i = 0; i < 32; i++) if(inport_b(base + i) != 0xff) return 0;
    return 1;
}
static int valid_rtl_irq(int irq)
{
    return irq >= 0 && irq < NR_IRQS &&
        ((0x9e38U >> irq) & 1) && !irq_table[irq];
}
static int rtl_pnp_config(int csn)
{
    static const unsigned short ports[] = {0x300,0x340,0x320,0x360,0x280,0x2a0,0x240,0};
    static const unsigned char irqs[] = {10,11,9,5,0};
    unsigned int base, old_base;
    int irq, old_irq, enabled, i;
    pnp_write(3, csn);
    pnp_write(7, 0);
    enabled = pnp_read(0x30) & 1;
    old_base = (pnp_read(0x60) << 8) | pnp_read(0x61);
    old_irq = pnp_read(0x70) & 15;
    if(old_irq == 2) old_irq = 9;
    base = old_base;
    irq = old_irq;
    /* Preserve active, usable firmware settings. If inactive, allocate
     * from conservative candidates; this is not a general PnP allocator. */
    if(!enabled || base < 0x200 || base > 0x3e0 || (base & 31) || !valid_rtl_irq(irq)) {
        pnp_write(0x30, 0);
        if(!port_free(base)) {
            for(i = 0; ports[i] && !port_free(ports[i]); i++);
            base = ports[i];
        }
        /* Avoid IRQs used by the PS/2 mouse, IDE and serial ports. */
        if(!valid_rtl_irq(irq) || (irq != 5 && irq != 9 && irq != 10 && irq != 11)) {
            for(i = 0; irqs[i] && !valid_rtl_irq(irqs[i]); i++);
            irq = irqs[i];
        }
        if(!base || !irq) {
            printk("RTL8019AS: no available ISA resources.\n");
            pnp_write(0x30, enabled);
            return -1;
        }
        pnp_write(0x31, 0);
        pnp_write(0x60, base >> 8);
        pnp_write(0x61, base & 255);
        pnp_write(0x70, irq);
        pnp_write(0x71, 2); /* ISA PnP high-true edge triggered */
        pnp_write(0x30, 1);
        pnp_delay();
    }
    if(!(pnp_read(0x30) & 1) || (unsigned int)((pnp_read(0x60) << 8) | pnp_read(0x61)) != base ||
       ((pnp_read(0x70) & 15) != irq && !(irq == 9 && (pnp_read(0x70) & 15) == 2))) {
        printk("RTL8019AS: PnP activation readback failed.\n");
        return -1;
    }
    ne_io = base;
    rtl_irq_hint = irq;
    rtl_pnp_selected = 1;
    printk("RTL8019AS: PnP CSN %d active at 0x%x IRQ %d.\n", csn, base, irq);
    return 0;
}
static int rtl_pnp_activate(int realtek)
{
    unsigned char id[9];
    int csn, free_csn, i, value, result;
    result = -1;
    free_csn = 0;
    pnp_key(realtek);
    pnp_write(0, pnp_read_port >> 2);
    /* First look for firmware-assigned CSNs. Never reset all CSNs. */
    for(csn = 1; csn < 256; csn++) {
        pnp_write(3, csn);
        if(pnp_read(6) != csn || pnp_read(5) == 0xff) {
            if(!free_csn) free_csn = csn;
            continue;
        }
        for(i = 0; i < 4; i++) {
            value = pnp_resource_byte();
            if(value < 0) break;
            id[i] = value;
        }
        if(i == 4 && rtl_pnp_id(id)) {
            result = rtl_pnp_config(csn);
            goto done;
        }
    }
    /* Isolate an unnumbered card. With the RT key this should be a
     * Realtek card; do not claim or configure a different vendor. */
    pnp_write(3, 0);
    pnp_write(0, pnp_read_port >> 2);
    pnp_delay(); pnp_delay(); pnp_delay();
    if(pnp_serial(id)) {
        printk("RTL8019AS: isolation ID %02x %02x %02x %02x.\n", id[0],id[1],id[2],id[3]);
        if(free_csn && rtl_pnp_id(id)) {
            pnp_write(6, free_csn);
            result = rtl_pnp_config(free_csn);
        }
    }
done:
    pnp_write(2, 2); /* return to Wait-for-Key; preserve active resources */
    return result;
}

static int wait_isr(unsigned char mask)
{
    int n;
    for(n = 0; n < POLLS; n++) {
        if(rd(ISR) & mask) return 0;
    }
    return -1;
}
/* The host transfers words; odd byte counts are rounded up only on the bus.
 * Caller serializes register paging and remote DMA with interrupts disabled.
 */
static int remote_dma(unsigned int addr, unsigned char *buf, int len, int write)
{
    unsigned int word, count;
    int i, error;
    count = rtl_word ? ((len + 1) & ~1U) : (unsigned int)len;
    wr(CR, START);
    wr(ISR, RDC);
    wr(RBCR0, count & 255);
    wr(RBCR1, count >> 8);
    wr(RSAR0, addr & 255);
    wr(RSAR1, addr >> 8);
    wr(CR, write ? 0x12 : 0x0a);
    for(i = 0; i < len; i += rtl_word ? 2 : 1) {
        if(!rtl_word) {
            if(write) wr(NE_DATA, buf[i]);
            else buf[i] = rd(NE_DATA);
            continue;
        }
        if(write) {
            word = buf[i];
            if(i + 1 < len) word |= (unsigned int)buf[i + 1] << 8;
            outport_w(ne_io + NE_DATA, word);
        } else {
            word = inport_w(ne_io + NE_DATA);
            buf[i] = word & 255;
            if(i + 1 < len) buf[i + 1] = word >> 8;
        }
    }
    error = wait_isr(RDC);
    wr(CR, START);
    wr(ISR, RDC);
    return error;
}
/* RTL-specific identity, independent of the optional PROM signature. */
static int rtl_identify(void)
{
    unsigned char cmd;
    cmd = rd(CR);
    if(cmd == 0xff || !(cmd & 0x03)) return 0;
    if((cmd & 0xc0) == 0) return rd(0x0a) == 0x50 && rd(0x0b) == 0x70;
    /* Only change page if CR looks like a stopped DP8390. */
    if(!rtl_pnp_selected || (cmd & 0x3f) != STOP) return 0;
    wr(CR, STOP);
    if(rd(0x0a) == 0x50 && rd(0x0b) == 0x70) return 1;
    wr(CR, cmd);
    return 0;
}
static int rtl_config_irq(void)
{
    static const unsigned char map[] = {9,3,4,5,10,11,12,15};
    int cfg;
    wr(CR, STOP | 0xc0);
    cfg = rd(4);
    wr(CR, STOP);
    if(cfg == 0xff) return -1;
    return map[(cfg >> 4) & 7];
}
static int probe(unsigned char *mac, int qemu)
{
    unsigned char prom[32];
    const char *name;
    int i, any, all_ff, duplicated;
    name = qemu ? "QEMU ISA NE2000" : "RTL8019AS";
    if(qemu) {
        /* QEMU's ISA adapter exposes the RTL8029 ID on page zero, even
         * when the cold command register is zero. No RTL configuration page. */
        if((rd(CR) & 0xc0) || rd(RBCR0) != 0x50 || rd(RBCR1) != 0x43) return -1;
    } else {
        if(!rtl_identify()) return -1;
        printk("RTL8019AS: chip ID 50 70 at 0x%x.\n", ne_io);
        /* Record strap/firmware resources before a reset. */
        if(rtl_irq_hint < 0) rtl_irq_hint = rtl_config_irq();
    }
    wr(CR, STOP); wr(IMR, 0); wr(ISR, 0xff);
    wr(DCR, 0x48);
    wr(RBCR0, 0); wr(RBCR1, 0);
    wr(RCR, 0x20); wr(TCR, 0x02);
    wr(IMR, 0); wr(ISR, 0xff);
    wr(RSAR0, 0); wr(RSAR1, 0);
    wr(RBCR0, sizeof(prom)); wr(RBCR1, 0);
    wr(CR, 0x0a);
    for(i = 0; i < (int)sizeof(prom); i++) prom[i] = rd(NE_DATA);
    if(wait_isr(RDC)) {
        printk("%s: PROM DMA timeout ISR=%02x.\n", name, rd(ISR));
        goto fail;
    }
    wr(CR, START); wr(ISR, RDC);
    if(qemu && (prom[28] != 0x57 || prom[29] != 0x57 ||
                prom[30] != 0x57 || prom[31] != 0x57)) goto fail;
    printk("%s: PROM:", name);
    for(i = 0; i < (int)sizeof(prom); i++) printk(" %02x", prom[i]);
    printk("\n");
    duplicated = 1;
    for(i = 0; i < 12; i += 2) if(prom[i] != prom[i+1]) duplicated = 0;
    rtl_word = duplicated;
    rtl_ring_end = rtl_word ? 0x80 : 0x60;
    any = 0; all_ff = 1;
    for(i = 0; i < 6; i++) {
        mac[i] = prom[i * (duplicated ? 2 : 1)];
        any |= mac[i];
        if(mac[i] != 0xff) all_ff = 0;
    }
    if(!any || all_ff || (mac[0] & 1)) {
        printk("%s: invalid station MAC.\n", name);
        goto fail;
    }
    /* Verify actual SRAM data path before handing card to lwIP. */
    {
        unsigned char pattern[4] = {0x96,0x3c,0xa5,0x69}, readback[4], dummy[2];
        int attempt, ok;
        ok = 0;
        for(attempt = 0; attempt < 2; attempt++) {
            wr(DCR, rtl_word ? 0x49 : 0x48);
            if(!remote_dma(0x4000, dummy, 2, 0) &&
               !remote_dma(0x4000, pattern, 4, 1) &&
               !remote_dma(0x4000, readback, 4, 0)) {
                for(i = 0; i < 4 && pattern[i] == readback[i]; i++);
                if(i == 4) { ok = 1; break; }
            }
            rtl_word = !rtl_word;
        }
        if(!ok) {
            printk("%s: packet SRAM test failed.\n", name);
            goto fail;
        }
        rtl_ring_end = rtl_word ? 0x80 : 0x60;
        printk("%s: %d-bit DMA SRAM test passed.\n", name, rtl_word ? 16 : 8);
    }
    wr(CR, STOP); wr(IMR, 0);
    return 0;
fail:
    wr(CR, STOP); wr(IMR, 0);
    return -1;
}
/* The 8259 IRR records incoming requests even when masked. Use a real
 * remote DMA completion to generate an IRQ with CPU interrupts disabled.
 * Exclude pre-existing requests and IRQs already claimed by other drivers.
 * An ambiguous result is a failure, never a guess. */
#ifndef NE2000_IRQ
static unsigned int pic_pending(void)
{
    unsigned int lo, hi;
    outport_b(PIC_MASTER, PIC_READ_IRR);
    outport_b(PIC_SLAVE, PIC_READ_IRR);
    lo = inport_b(PIC_MASTER);
    hi = inport_b(PIC_SLAVE);
    return lo | (hi << 8);
}
#endif
static int detect_irq(void)
{
#ifdef NE2000_IRQ
    int irq;
    irq = NE2000_IRQ == 2 ? 9 : NE2000_IRQ;
    if(irq < 3 || irq >= NR_IRQS || irq_table[irq]) return -1;
    return irq;
#else
    unsigned int before, observed, candidates;
    unsigned char dummy;
    int irq, found, n;
    candidates = (1U << 3) | (1U << 4) | (1U << 5) |
        (1U << 9) | (1U << 10) | (1U << 11) | (1U << 12) |
        (1U << 15);
    for(irq = 0; irq < NR_IRQS; irq++)
        if(irq_table[irq]) candidates &= ~(1U << irq);
    wr(CR, STOP);
    wr(IMR, 0);
    wr(ISR, 0xff);
    wr(DCR, 0x48);
    wr(RCR, 0x20);
    wr(TCR, 0x02);
    wr(RSAR0, 0); wr(RSAR1, 0);
    wr(RBCR0, 1); wr(RBCR1, 0);
    before = pic_pending();
    wr(IMR, RDC);
    wr(CR, 0x0a);
    dummy = rd(NE_DATA);
    (void)dummy;
    observed = 0;
    for(n = 0; n < POLLS; n++) {
        observed |= pic_pending() & ~before & candidates;
        if((rd(ISR) & RDC) && observed) break;
    }
    if(!(rd(ISR) & RDC)) observed = 0;
    wr(IMR, 0);
    wr(CR, STOP);
    wr(ISR, 0xff);
    found = -1;
    for(irq = 0; irq < NR_IRQS; irq++) {
        if(observed & (1U << irq)) {
            if(found >= 0) return -1;
            found = irq;
        }
    }
    if(found < 0) printk("NE2000: IRQ auto-detection failed (IRR before=%04x after=%04x, candidates=%04x).\n", before, observed, candidates);
    return found;
#endif
}

static int configure(struct netdevice *nd)
{
    int i;
    /* DP8390 stop/reinitialize avoids reloading RTL8019 EEPROM resource settings. */
    wr(CR, STOP); wr(IMR, 0); wr(ISR, 0xff);
    wr(DCR, rtl_word ? 0x49 : 0x48);
    wr(RBCR0, 0);
    wr(RBCR1, 0);
    wr(RCR, 0x20);
    wr(TCR, 0x02);
    wr(TPSR, TX_PAGE);
    wr(PSTART, RX_FIRST);
    wr(PSTOP, RX_END);
    wr(BNRY, RX_FIRST);
    wr(CR, STOP | PAGE1);
    for(i = 0; i < 6; i++) wr(1 + i, nd->mac[i]);
    wr(7, RX_FIRST + 1); /* CURR */
    for(i = 0; i < 8; i++) wr(8 + i, 0);
    wr(CR, STOP);
    wr(ISR, 0xff);
    wr(CR, START);
    wr(TCR, 0);
    wr(RCR, 0x04); /* station address and broadcast */
    wr(IMR, IRQ_MASK);
    return 0;
}
static int ne_open(struct netdevice *nd)
{
    unsigned int flags;
    struct netif *netif;
    if(active) return 0;
    SAVE_FLAGS(flags); CLI();
    if(configure(nd)) {
        RESTORE_FLAGS(flags);
        return -EIO;
    }
    active = 1;
    RESTORE_FLAGS(flags);
    netif = nd->lwip_netif;
    netif_set_up(netif);
    netif_set_link_up(netif); /* generic NE2000 has no common link detector */
    return 0;
}
static int ne_close(struct netdevice *nd)
{
    unsigned int flags;
    struct netif *netif;
    ip4_addr_t zero;
    SAVE_FLAGS(flags); CLI();
    active = 0;
    wr(CR, STOP);
    wr(IMR, 0);
    wr(ISR, 0xff);
    ne_bottom.flags &= ~BH_ACTIVE;
    RESTORE_FLAGS(flags);
    netif = nd->lwip_netif;
    netif_set_link_down(netif);
    netif_set_down(netif);
    zero.addr = 0;
    netif_set_addr(netif, &zero, &zero, &zero);
    return 0;
}
static err_t ne_send(struct netif *netif, struct pbuf *p)
{
    unsigned int flags;
    int len, wirelen;
    err_t result;
    (void)netif;
    if(!active || p->tot_len < ETH_PAD_SIZE + 14) return ERR_IF;
    len = p->tot_len - ETH_PAD_SIZE;
    if(len > MAX_FRAME) return ERR_BUF;
    wirelen = len < MIN_FRAME ? MIN_FRAME : len;
    SAVE_FLAGS(flags); CLI();
    result = ERR_IF;
    if(!active || (rd(CR) & TXP)) goto done;
    if(pbuf_copy_partial(p, txbuf, len, ETH_PAD_SIZE) != len) goto done;
    if(wirelen > len) memset_b(txbuf + len, 0, wirelen - len);
    /* Prime remote DMA with a read (8390 remote-write erratum). */
    {
        unsigned char dummy[2];
        if(remote_dma(TX_PAGE << 8, dummy, 2, 0)) goto done;
    }
    if(remote_dma(TX_PAGE << 8, txbuf, wirelen, 1)) goto done;
    wr(ISR, PTX | TXE);
    wr(TPSR, TX_PAGE);
    wr(TBCR0, wirelen & 255);
    wr(TBCR1, wirelen >> 8);
    wr(CR, START | TXP);
    result = ERR_OK;
done:
    RESTORE_FLAGS(flags);
    return result;
}
static int next_page(int page)
{
    page++;
    return page == RX_END ? RX_FIRST : page;
}
static int ring_read(unsigned int addr, unsigned char *buf, int len)
{
    int first;
    first = (RX_END << 8) - addr;
    if(first >= len) return remote_dma(addr, buf, len, 0);
    if(remote_dma(addr, buf, first, 0)) return -1;
    return remote_dma(RX_FIRST << 8, buf + first, len - first, 0);
}
/* RX runs in the IRQ handler, following Fiwix's RTL8139 design. */
static int receive(struct netif *netif)
{
    unsigned char header[4];
    int page, curr, next, count, len, expected, i;
    struct pbuf *p;
    for(i = 0; i < RX_END - RX_FIRST; i++) {
        page = next_page(rd(BNRY));
        wr(CR, START | PAGE1);
        curr = rd(7);
        wr(CR, START);
        if(curr < RX_FIRST || curr >= RX_END || page < RX_FIRST || page >= RX_END) return -1;
        if(page == curr) return 0;
        if(remote_dma(page << 8, header, 4, 0)) return -1;
        next = header[1];
        count = header[2] | ((int)header[3] << 8);
        if(next < RX_FIRST || next >= RX_END || next == page || count < 64 || count > MAX_FRAME + 4) return -1;
        expected = page + ((count + 4 + 255) >> 8);
        if(expected >= RX_END) expected -= RX_END - RX_FIRST;
        /* Some 8390 variants advance one additional page at a boundary. */
        if(next != expected && next != next_page(expected)) return -1;
        len = count - 4; /* strip Ethernet FCS */
        if((header[0] & 0x0f) == 1) {
            if(ring_read((page << 8) + 4, rxbuf, len)) return -1;
            p = pbuf_alloc(PBUF_RAW, len + ETH_PAD_SIZE, PBUF_RAM);
            if(p) {
#if ETH_PAD_SIZE
                pbuf_remove_header(p, ETH_PAD_SIZE);
#endif
                if(pbuf_take(p, rxbuf, len) != ERR_OK) {
                    pbuf_free(p);
                } else {
#if ETH_PAD_SIZE
                    pbuf_add_header(p, ETH_PAD_SIZE);
#endif
                    if(netif->input(p, netif) != ERR_OK) pbuf_free(p);
                    else ne_bottom.flags |= BH_ACTIVE;
                }
            }
        }
        wr(BNRY, next == RX_FIRST ? RX_END - 1 : next - 1);
    }
    return -1; /* receive budget exhausted: recover rather than strand frames */
}
static void ne_irq(int irq, struct sigcontext *sc)
{
    unsigned char status;
    int i;
    (void)irq; (void)sc;
    if(!active) return;
    for(i = 0; i < 8; i++) {
        status = rd(ISR) & IRQ_MASK;
        if(!status) return;
        wr(ISR, status);
        if(status & CNT) { rd(0x0d); rd(0x0e); rd(0x0f); }
        /* Conservative recovery: reset ring, discard queued RX/TX. */
        if((status & OVW) || ((status & (PRX | RXE)) && receive(device->lwip_netif))) {
            if(configure(device)) {
                active = 0;
                wr(IMR, 0);
                printk("NE2000: recovery failed; cycle interface.\n");
            }
            return;
        }
    }
}
static void ne_bh(struct sigcontext *sc)
{
    (void)sc;
    tcpip_callback(netdevice_lwip_callback, NULL);
}
static err_t ne_lwip_init(struct netif *netif)
{
    struct netdevice *nd;
    nd = netif->state;
    netif->name[0] = 'e';
    netif->name[1] = 't';
    netif->hwaddr_len = ETH_HWADDR_LEN;
    memcpy_b(netif->hwaddr, nd->mac, ETH_HWADDR_LEN);
    netif->mtu = 1500;
    netif->flags = NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP;
    netif->output = etharp_output;
    netif->linkoutput = ne_send;
    return ERR_OK;
}
void ne2000_init(void)
{
    struct netdevice *nd;
    struct netif *netif;
    unsigned char mac[6];
    unsigned int flags;
    int i, qemu;
    if(device) return;
    SAVE_FLAGS(flags); CLI();
    ne_irqno = -1;
    qemu = 0;
    /* Already-active jumper / jumperless or BIOS-configured adapter first. */
    for(i = 0; probe_ports[i]; i++) {
        ne_io = probe_ports[i];
        rtl_irq_hint = -1;
        if(!probe(mac, 0)) break;
    }
    if(!probe_ports[i]) {
        printk("RTL8019AS: no active chip; trying ISA PnP.\n");
        rtl_irq_hint = -1;
        if(rtl_pnp_activate(1) && rtl_pnp_activate(0)) {
            printk("RTL8019AS: no matching ISA PnP card found.\n");
            ne_io = QEMU_NE2000_IO;
            if(probe(mac, 1)) goto probe_done;
            qemu = 1;
        } else if(probe(mac, 0)) {
            printk("RTL8019AS: activated, but hardware probe failed at 0x%x.\n", ne_io);
            goto probe_done;
        }
    }
    if(valid_rtl_irq(rtl_irq_hint)) {
        ne_irqno = rtl_irq_hint;
        printk("RTL8019AS: using %s IRQ %d.\n", rtl_pnp_selected ? "PnP" : "CONFIG1", ne_irqno);
    } else ne_irqno = detect_irq();
probe_done:
    RESTORE_FLAGS(flags);
    if(ne_irqno < 0) {
        printk("NE2000: initialization failed; see diagnostics above.\n");
        return;
    }
    nd = netdevice_alloc();
    if(!nd) return;
    netif = (struct netif *)kmalloc(sizeof(struct netif));
    if(!netif) { kfree((unsigned int)nd); return; }
    memset_b(netif, 0, sizeof(struct netif));
    sprintk(nd->name, "eth%d", ether_count);
    nd->num = if_count;
    nd->flags = IFF_BROADCAST;
    nd->type = ARPHRD_ETHER;
    nd->family = AF_INET;
    nd->ioaddr = ne_io;
    nd->lwip_netif = netif;
    nd->open = ne_open;
    nd->close = ne_close;
    memcpy_b(nd->mac, mac, 6);
    if(!netif_add(netif, NULL, NULL, NULL, nd, ne_lwip_init, tcpip_input)) goto free_dev;
    ne_interrupt.name = nd->name;
    if(register_irq(ne_irqno, &ne_interrupt)) {
        netif_remove(netif);
        goto free_dev;
    }
    device = nd;
    add_bh(&ne_bottom);
    enable_irq(ne_irqno);
    register_netdevice(nd);
    netif_set_default(netif);
    if_count++;
    ether_count++;
    printk("%s: %s at 0x%x IRQ %d, MAC %02x:%02x:%02x:%02x:%02x:%02x\n",
        nd->name, qemu ? "QEMU ISA NE2000" : "Realtek RTL8019AS",
        ne_io, ne_irqno, mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    return;
free_dev:
    kfree((unsigned int)netif);
    kfree((unsigned int)nd);
}
#endif
