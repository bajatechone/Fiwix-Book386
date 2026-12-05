#!/usr/bin/env python3
"""Exercise the ATA IRQ14, audio window, PIC mask and timer paths."""

from pathlib import Path
import subprocess
import tempfile


root = Path(__file__).resolve().parents[3]
timer = (root / "kernel/timer.c").read_text()
ata = (root / "drivers/block/ata.c").read_text()
disk = (root / "drivers/block/ata_hd.c").read_text()
irq = (root / "kernel/irq.c").read_text()
pic = (root / "kernel/pic.c").read_text()
pio = (root / "drivers/char/covox-pio.inc").read_text()


def between(source, first, after):
    start = source.index(first)
    return source[start:source.index(after, start)]


implementation = "\n".join((
    "\n".join(line for line in pic.splitlines() if not line.startswith("#include")),
    pio,
    between(timer, "static struct callout *get_free_callout(", "void irq_timer("),
    between(timer, "void do_callouts_bh(", "void get_system_time("),
    between(ata, "static struct interrupt irq_config_ide", "static void ata_identify_device("),
    between(ata, "static void ata_primary_pair_irq(", "void irq_ide1("),
    between(ata, "void irq_ide1(", "extern unsigned int c7_ata_timeouts;"),
    between(ata, "extern unsigned int c7_ata_timeouts;", "void ide1_timer("),
    between(ata, "int ata_set_timeout(", "static int ata_select_drv_poll(struct ide *ide,"),
    between(irq, "void irq_handler(", "void unknown_irq_handler("),
    between(irq, "void do_bh(", "void irq_init("),
    between(disk, "unsigned int c7j_read_pairs,", "static int pio_write("),
))

mock = r"""
#include <assert.h>
#include <errno.h>
#undef errno
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <fiwix/covox.h>
#include <fiwix/pic.h>

#define IDE_PRIMARY 0
#define IDE0_IRQ 14
#define IDE_SECONDARY 1
#define NR_IDE_CTRLS 2
#define BH_ACTIVE 1
#define WAIT_FOR_DISK 100U
#define WAKEUP_AND_RETURN 1
#define ATA_IRQ_BIT (1U << (IDE0_IRQ & 7))
#define MAX_SPU_NOTICES 10
#define BR_PROCESSING 1
#define BR_COMPLETED 2
#define AREA_CALLOUT 0
#define ATA_HD_SECTSIZE 512
#define ATA_READ_PIO 0x20
#define ATA_COMMAND 7
#define ATA_STATUS 7
#define ATA_ERROR 1
#define ATA_DATA 0
#define ATA_ERR_ABRT 4
#define ATA_STAT_BSY 0x80
#define ATA_STAT_RDY 0x40
#define ATA_STAT_DWF 0x20
#define ATA_STAT_DRQ 0x08
#define ATA_STAT_ERR 0x01
#define DRIVE_NO_READ_PAIR 1
#define DRIVE_REQUIRES_LBA 2
#define GET_DRIVE_NUM(dev) ((dev) & 1)
#define MAJOR(dev) (dev)
#define MINOR(dev) (dev)
#define printk(...) ((void)0)

struct sigcontext { int unused; };
struct interrupt {
    unsigned int ticks;
    const char *name;
    void (*handler)(int, struct sigcontext *);
    struct interrupt *next;
};
struct bh {
    int flags;
    void (*fn)(struct sigcontext *);
    struct bh *next;
};
static struct interrupt *irq_table[16];
static struct bh *bh_table;
static struct { unsigned int irqs, sirqs; } kstat;
struct callout_req { void (*fn)(unsigned int); unsigned int arg; };
struct callout {
    int expires;
    void (*fn)(unsigned int);
    unsigned int arg;
    struct callout *next;
};

struct ide;
struct xfer_data {
    int cmd, nrsectors, sectors_to_io, count, read_pair_left, dev;
    unsigned int offset, block, datalen;
    char *buffer;
    int (*rw_end_fn)(struct ide *, struct xfer_data *);
};
struct ata_drv {
    char *dev_name;
    unsigned int flags, nr_sects;
    struct { unsigned int logic_spt; } ident;
    struct { void (*copy_read_fn)(unsigned, void *, unsigned); int copy_raw_factor; } xfer;
    int (*read_fn)(struct ide *, struct ata_drv *, struct xfer_data *);
};
struct device { void *requests_queue, *xfer_data; };
struct ide {
    int channel, irq_timeout, wait_interrupt, irq;
    unsigned int base;
    void (*timer_fn)(unsigned int);
    struct callout_req creq;
    struct device *device;
    void *pci_dev;
    struct ata_drv drive[2];
};
struct blk_request {
    struct device *device;
    struct blk_request *next, *head_group;
    int status, errno, block, left;
};

static struct ide controller, *ide_table = &controller;
static struct device device;
static struct xfer_data transfer;
static struct blk_request request;
static struct callout pool[2], *callout_head, *callout_pool_head;
static struct xfer_data *primary_pair_waiting;
static unsigned int primary_pair_deadline;
static char read_buffer[2048];
static unsigned int clock_ticks, cpu_flags;
static unsigned int last_lba, issued, copied, wakeups, status, count;
static unsigned int master_mask, slave_mask, irq_acks, slave_eoi, early_audio;
static unsigned int status_checked, irq_asserted, wakeups_with_if;
static unsigned int irq_before_timeout_lock;
static unsigned int covox_pit_irqs, covox_fast_active;
static struct interrupt covox_interrupt;
unsigned int covox_pit_state;
extern unsigned int covox_pio_pit_active;
#define irq_masked (slave_mask & ATA_IRQ_BIT)
unsigned int c7_ata_timeouts;
#define CURRENT_TICKS clock_ticks
#define IF_FLAG 0x200U
#define SAVE_FLAGS(flags) ((flags) = cpu_flags)
#define RESTORE_FLAGS(flags) (cpu_flags = (flags))
#define CLI() disable_interrupts()
#define STI() allow_audio()
#define memset_b memset

void del_callout(struct callout_req *);
void irq_ide0(int, struct sigcontext *);
void irq_ide1(int, struct sigcontext *);
int ata_set_timeout(struct ide *, int, int);
void ata_end_request(struct ide *);
int ata_pio_read_pair_transfer(struct ide *, struct xfer_data *, int *);
int ata_pio_read_pair_error(struct ide *, struct xfer_data *, int);
void ata_pio_read_pair_advance(struct xfer_data *);
extern unsigned int ata_irq14_deferred;

static void read_irq(void);
static void bottom_half(void);
static void disable_interrupts(void) {
    if (irq_before_timeout_lock) {
        irq_before_timeout_lock = 0;
        assert(cpu_flags == IF_FLAG);
        read_irq();
        bottom_half();
    }
    cpu_flags &= ~IF_FLAG;
}

static int can_lock_area(int unused) { return 1; }
static void unlock_area(int unused) {}
static void wakeup(void *object) {
    assert(object == &request);
    wakeups++;
    wakeups_with_if += !!cpu_flags;
}
static void run_blk_request(struct device *object) { assert(object == &device); }
static void allow_audio(void) {
    assert(!cpu_flags);
    cpu_flags = IF_FLAG;
    if (covox_pio_pit_active) {
        assert(covox_pit_state == COVOX_PIT_PLAY && master_mask == 0xfe);
        if (irq_asserted && !irq_masked) early_audio++;
        covox_pit_irqs++;
    }
}
static int ata_io(struct ide *ide, struct ata_drv *drive, unsigned int lba, int sectors) {
    assert(!covox_pio_pit_active);
    last_lba = lba;
    count = sectors;
    return 0;
}
static void outport_b(unsigned int port, unsigned int value) {
    if (port == PIC_MASTER + DATA) {
        assert(!cpu_flags && value == pic_master_mask);
        master_mask = value;
        return;
    }
    if (port == PIC_SLAVE + DATA) {
        assert(value == pic_slave_mask);
        if (cpu_flags) assert(covox_pio_pit_active && master_mask == 0xfe);
        if (irq_masked && !(value & ATA_IRQ_BIT) && irq_asserted) {
            assert(!ata_irq14_deferred && controller.wait_interrupt);
            assert(primary_pair_waiting == &transfer);
            assert(primary_pair_deadline == clock_ticks + WAIT_FOR_DISK);
            assert(!callout_head);
        }
        slave_mask = value;
        return;
    }
    if (port == PIC_SLAVE || port == PIC_MASTER) {
        if (value == PIC_READ_IRR || value == PIC_READ_ISR) return;
        assert(value == EOI && irq_masked);
        if (port == PIC_SLAVE) {
            assert(!slave_eoi);
            slave_eoi = 1;
        } else {
            assert(slave_eoi);
            slave_eoi = 0;
            irq_acks++;
        }
        return;
    }
    assert(!covox_pio_pit_active && port == controller.base + ATA_COMMAND && value == ATA_READ_PIO);
    assert(controller.wait_interrupt);
    if (primary_pair_waiting) {
        assert(primary_pair_waiting == &transfer && !callout_head);
        assert(primary_pair_deadline == clock_ticks + WAIT_FOR_DISK);
    }
    issued++;
}
static int inport_b(unsigned int port) {
    if (port == PIC_MASTER || port == PIC_SLAVE) return 0;
    if (port == controller.base + ATA_ERROR) {
        assert(!covox_pio_pit_active && !cpu_flags);
        return ATA_ERR_ABRT;
    }
    assert(port == controller.base + ATA_STATUS);
    if (irq_asserted) assert(irq_masked && !slave_eoi && irq_acks);
    if (controller.irq_timeout && ata_irq14_deferred) assert(irq_masked && cpu_flags == IF_FLAG);
    status_checked = 1;
    irq_asserted = 0;
    return status;
}
static int ata_wait_nobusy(struct ide *ide) { return inport_b(ide->base + ATA_STATUS); }
static void ata_error(struct ide *ide, int status) { assert(!covox_pio_pit_active); }
static void copy_sector(unsigned int port, void *buffer, unsigned int words) {
    assert(port == controller.base + ATA_DATA && words == 256);
    assert(buffer == read_buffer + copied * ATA_HD_SECTSIZE);
    assert(status_checked);
    status_checked = 0;
    copied++;
}
"""

checks = r"""
static void reset(unsigned int mode, unsigned int sector_count)
{
    controller = (struct ide){ .channel = IDE_PRIMARY, .irq = IDE0_IRQ, .base = 0x1f0,
        .timer_fn = ide0_timer, .device = &device };
    controller.drive[0] = (struct ata_drv){
        "hda", DRIVE_REQUIRES_LBA, 4096, {63}, {copy_sector, 2}, pio_read };
    transfer = (struct xfer_data){
        .cmd = ATA_READ_PIO, .nrsectors = 1, .sectors_to_io = sector_count,
        .block = 10, .offset = 80, .buffer = read_buffer, .datalen = 512,
        .rw_end_fn = pio_read_end };
    request = (struct blk_request){ .device = &device, .status = BR_PROCESSING };
    device = (struct device){ &request, &transfer };
    pool[0].next = &pool[1];
    pool[1].next = NULL;
    callout_head = NULL;
    callout_pool_head = &pool[0];
    irq_table[IDE0_IRQ] = &irq_config_ide[IDE_PRIMARY];
    irq_config_ide[IDE_PRIMARY].next = NULL;
    bh_table = &primary_pair_bh;
    primary_pair_bh.flags = 0;
    covox_pio_opt_in = mode;
    covox_pio_trace = 0;
    covox_pit_state = COVOX_PIT_PLAY;
    covox_pit_irqs = covox_pio_pit_active = 0;
    covox_pio_reset_probes();
    clock_ticks = primary_pair_deadline = irq_before_timeout_lock = 0;
    last_lba = issued = copied = wakeups = count = wakeups_with_if = 0;
    irq_acks = status_checked = irq_asserted = slave_eoi = early_audio = 0;
    CLI();
    pic_write_mask(PIC_MASTER, 0xf8);
    pic_write_mask(PIC_SLAVE, 0xbf);
    cpu_flags = IF_FLAG;
    status = ATA_STAT_RDY | ATA_STAT_DRQ;
    primary_pair_waiting = primary_pair_completed = NULL;
    ata_irq14_deferred = ATA_IRQ14_IDLE;
    c7n_deferred_sectors = c7n_pair_timeouts = c7_ata_timeouts = 0;
    c7j_read_pairs = c7j_read_pair_fallbacks = 0;
}

static int start(void)
{
    int result;
    CLI();
    result = pio_read(&controller, &controller.drive[0], &transfer);
    cpu_flags = IF_FLAG;
    return result;
}

static void read_irq(void)
{
    struct sigcontext frame = {0};
    assert(!irq_masked);
    irq_asserted = 1;
    CLI();
    irq_handler(IDE0_IRQ, frame);
    assert(!cpu_flags && !covox_pio_pit_active && !irq_asserted && !slave_eoi);
    assert(master_mask == 0xf8 && pic_master_mask == master_mask && pic_slave_mask == slave_mask);
    cpu_flags = IF_FLAG;
}

static void bottom_half(void)
{
    struct sigcontext frame = {0};
    assert(cpu_flags == IF_FLAG);
    do_bh(frame);
    assert(cpu_flags == IF_FLAG);
}

static void tick(unsigned int ticks)
{
    while (ticks--) {
        clock_ticks++;
        if (callout_head && callout_head->expires > 0)
            callout_head->expires--;
        ata_primary_pair_tick();
        do_callouts_bh(NULL);
        assert(cpu_flags == IF_FLAG);
    }
}

int main(void)
{
    /* Both sectors complete even when no general callout slot is available. */
    reset(COVOX_PIO_COMPACT, 2);
    callout_pool_head = NULL;
    assert(!start() && issued == 1 && count == 2 && primary_pair_waiting == &transfer);
    read_irq();
    assert(early_audio == 1 && irq_acks == 1);
    assert(copied == 1 && transfer.count == 0 && !controller.wait_interrupt);
    assert(irq_masked && ata_irq14_deferred == ATA_IRQ14_QUEUED && !wakeups);
    assert(!callout_head && !primary_pair_waiting);
    tick(WAIT_FOR_DISK);
    ide0_timer(0);
    assert(!c7_ata_timeouts && !wakeups && irq_masked);
    irq_asserted = 1; /* Sector two asserted while IRQ14 was held. */
    bottom_half();
    assert(!irq_masked && transfer.count == 1 && controller.wait_interrupt);
    assert(primary_pair_waiting == &transfer && primary_pair_deadline == 2 * WAIT_FOR_DISK);
    assert(ata_irq14_deferred == ATA_IRQ14_IDLE && c7n_deferred_sectors == 1);
    read_irq();
    assert(copied == 2 && transfer.count == 1 && irq_masked && !wakeups && early_audio == 2);
    bottom_half();
    bottom_half();
    assert(c7n_deferred_sectors == 2 && !irq_masked && irq_acks == 2);
    assert(wakeups == 1 && wakeups_with_if == 1 && request.errno == 1024);
    assert(!callout_head && !primary_pair_waiting && !device.requests_queue);

    /* IRQ14 completes sector one between the deadline check and the lock. */
    reset(COVOX_PIO_COMPACT, 2);
    assert(!start());
    clock_ticks = primary_pair_deadline;
    irq_before_timeout_lock = 1;
    ata_primary_pair_tick();
    ide0_timer(0);
    assert(!irq_before_timeout_lock && !irq_masked && copied == 1 && !wakeups);
    assert(primary_pair_waiting == &transfer && !c7_ata_timeouts && controller.wait_interrupt);
    assert(!callout_head && primary_pair_deadline == clock_ticks + WAIT_FOR_DISK);

    /* The second hardware interrupt never arrives. */
    status = ATA_STAT_BSY;
    tick(WAIT_FOR_DISK - 1);
    assert(!wakeups && !c7_ata_timeouts);
    tick(1);
    assert(request.errno == -EIO && wakeups == 1 && !callout_head && copied == 1);
    assert(c7n_pair_timeouts == 1 && !controller.wait_interrupt && !irq_masked);

    reset(COVOX_PIO_COMPACT, 2);
    clock_ticks = UINT_MAX - WAIT_FOR_DISK / 2;
    assert(!start());
    read_irq();
    bottom_half();
    assert(primary_pair_deadline < clock_ticks);
    tick(WAIT_FOR_DISK - 1);
    assert(copied == 1 && !c7n_pair_timeouts);
    tick(1); /* Recover a data-ready sector across tick counter wrap. */
    assert(copied == 2 && request.errno == 1024 && c7n_pair_timeouts == 1 && !irq_masked);
    tick(WAIT_FOR_DISK);
    assert(wakeups == 1 && c7n_pair_timeouts == 1);

    reset(COVOX_PIO_COMPACT, 2);
    callout_pool_head = NULL;
    assert(!start());
    tick(WAIT_FOR_DISK); /* The second sector retains a fixed deadline after recovery. */
    assert(copied == 1 && !irq_masked && !wakeups && c7n_pair_timeouts == 1);
    assert(primary_pair_waiting == &transfer && controller.wait_interrupt && !callout_head);
    assert(primary_pair_deadline == 2 * WAIT_FOR_DISK);
    read_irq();
    bottom_half();
    assert(copied == 2 && request.errno == 1024 && !callout_head && !irq_masked);

    reset(COVOX_PIO_COMPACT, 2);
    assert(!start());
    status = ATA_STAT_RDY | ATA_STAT_ERR;
    read_irq();
    assert(c7j_read_pair_fallbacks == 1 && !irq_masked && !c7n_deferred_sectors);
    assert(issued == 2 && count == 1 && last_lba == 80 && callout_head->fn == ide0_timer);

    reset(COVOX_PIO_COMPACT, 2);
    callout_pool_head = NULL;
    assert(!start());
    status = ATA_STAT_RDY | ATA_STAT_ERR;
    read_irq();
    assert(issued == 1 && request.errno == -ENOMEM && wakeups == 1);
    assert(!controller.wait_interrupt && !irq_masked && !device.requests_queue);

    reset(COVOX_PIO_COMPACT, 2);
    assert(!start());
    read_irq();
    bottom_half();
    status = ATA_STAT_RDY | ATA_STAT_ERR;
    read_irq();
    assert(c7j_read_pair_fallbacks == 1 && issued == 2 && count == 1 && last_lba == 81);
    assert(copied == 1 && !irq_masked && !primary_pair_waiting && callout_head->fn == ide0_timer);
    status = ATA_STAT_RDY | ATA_STAT_DRQ;
    read_irq();
    assert(copied == 2 && request.errno == 1024 && !callout_head && !irq_masked);

    reset(COVOX_PIO_COMPACT, 4);
    assert(!start());
    read_irq();
    bottom_half();
    tick(WAIT_FOR_DISK - 1);
    read_irq();
    bottom_half();
    assert(issued == 2 && count == 2 && last_lba == 82 && primary_pair_waiting == &transfer);
    tick(1); /* The previous command's deadline has passed. */
    assert(!c7_ata_timeouts && controller.wait_interrupt && !irq_masked);
    read_irq();
    bottom_half();
    read_irq();
    bottom_half();
    assert(copied == 4 && wakeups == 1 && request.errno == 2048 && !callout_head);

    reset(2, 2);
    assert(!start());
    read_irq();
    assert(callout_head->fn == ide0_timer && !irq_masked && !c7n_deferred_sectors && !early_audio);
    read_irq();
    assert(copied == 2 && wakeups == 1 && !callout_head);

    reset(COVOX_PIO_COMPACT, 2);
    covox_pio_trace = 1;
    assert(!start() && !primary_pair_waiting && callout_head->fn == ide0_timer);
    read_irq();
    assert(copied == 1 && !irq_masked && !c7n_deferred_sectors);

    reset(COVOX_PIO_COMPACT, 2);
    assert(!start());
    covox_pit_state = COVOX_PIT_TAIL;
    read_irq();
    assert(!early_audio && copied == 1 && irq_masked);
    bottom_half();
    read_irq();
    bottom_half();
    assert(!early_audio && copied == 2 && request.errno == 1024 && !irq_masked);

    puts("PASS PIT leaf can run before IRQ14 PIC acknowledgment, masks are restored, and TAIL uses ordinary entry");
    puts("PASS fixed sector deadlines with an empty callout pool, wrap, and IRQ/rearm at expiry");
    puts("PASS deferred IRQ14 mask ownership, sector ordering, missing IRQ recovery, abort fallback and legacy mode");
    return 0;
}
"""

with tempfile.TemporaryDirectory() as directory:
    source = Path(directory) / "watchdog.c"
    binary = source.with_suffix("")
    source.write_text(mock + implementation + checks)
    subprocess.run(["gcc", "-I", str(root / "include"), "-std=c99", "-Wall", "-Wextra", "-Werror",
                    "-Wno-unused-parameter", str(source), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
