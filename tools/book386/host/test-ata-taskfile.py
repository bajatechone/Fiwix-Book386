#!/usr/bin/env python3
"""Compile the real ATA task-file scopes against deterministic ports."""
import subprocess
import sys
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[3]
if len(sys.argv) > 1:
    root = Path(sys.argv[1])
source = (root / "drivers/block/ata.c").read_text()
setup = source[source.index("static int ata_select_drv_poll(struct ide *,"):
               source.index("void ata_end_request(")]
select = source[source.index("static int ata_select_drv_poll(struct ide *ide,"):
                 source.index("struct ide *get_ide_controller(")]
mock = r"""
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#define ATA_FEATURES 1
#define ATA_SECCNT 2
#define ATA_SECTOR 3
#define ATA_LCYL 4
#define ATA_HCYL 5
#define ATA_DRVHD 6
#define ATA_READ_PIO 0x20
#define ATA_READ_MULTIPLE_PIO 0xc4
#define ATA_LBA_MODE 0xe0
#define ATA_CHS_MODE 0xa0
#define DRIVE_REQUIRES_LBA 8
#define MAX_IDE_ERR 3
#define COVOX_PIO_COMPACT 3
#define COVOX_PIO_PROBE_TASKFILE 0
#define COVOX_PIO_PROBE_TIMEOUT 1
#define __off_t unsigned int
struct ata_drv_ident { int sectors, heads; };
struct callout_req { void (*fn)(unsigned); int arg; };
struct ata_drv {
    unsigned int flags;
    int num;
    struct ata_drv_ident ident;
    const char *dev_name;
    struct { int cmd; } xd;
};
struct ide {
    int base, irq_timeout, wait_interrupt;
    void (*timer_fn)(unsigned);
    struct callout_req creq;
};
int ata_select_drv(struct ide *, int, int, unsigned char);
static unsigned int covox_pio_opt_in, covox_pio_trace;
static int active, opened, closed, writes, masked_writes, polls, fail_poll;
static int ports[6], values[6], probes[2], finished_probes[2], timeout_calls, warnings;
static unsigned int covox_pio_begin_extended(void)
{
    assert(!active);
    if(covox_pio_opt_in < 2) return 0;
    opened++;
    return active = 1;
}
static unsigned int covox_pio_begin_taskfile(void)
{
    assert(covox_pio_opt_in == COVOX_PIO_COMPACT);
    return covox_pio_begin_extended();
}
static void covox_pio_end(unsigned int window)
{
    if(window) { assert(active); active = 0; closed++; }
}
static unsigned int covox_pio_probe_begin(unsigned int section)
{
    assert(!active && covox_pio_trace);
    probes[section]++;
    return 1;
}
static void covox_pio_probe_end(unsigned int section, unsigned int probe)
{
    assert(probe == 1 && !active);
    finished_probes[section]++;
}
static int add_callout(struct callout_req *req, unsigned int timeout)
{
    assert(!active && req->arg == 0 && timeout == 100);
    timeout_calls++;
    return 0;
}
static int ata_wait_nobusy(struct ide *ide)
{
    (void)ide;
    polls++;
    return fail_poll && polls >= fail_poll;
}
static void ata_wait400ns(struct ide *ide) { (void)ide; }
static void outport_b(int port, unsigned char value)
{
    assert(writes < 6);
    ports[writes] = port;
    values[writes++] = value;
    if(!active) masked_writes++;
}
static void sector2chs(__off_t n, int *cyl, int *head, int *sector, struct ata_drv_ident *id)
{
    *cyl = n / (id->sectors * id->heads);
    *head = n / id->sectors % id->heads;
    *sector = n % id->sectors + 1;
}
#define printk(...) do { assert(!active); warnings++; } while(0)
"""
test = r"""
static void reset(void) { opened = closed = writes = masked_writes = polls = fail_poll = 0; }
int main(void)
{
    struct ide ide = {0x1f0, 0, 0, 0, {0,0}};
    struct ata_drv drive = {DRIVE_REQUIRES_LBA, 1, {63,16}, "hd", {ATA_READ_PIO}};
    covox_pio_opt_in = 2;
    assert(!ata_io(&ide,&drive,0x01123456,2));
    assert(!active && opened == 1 && closed == 1 && writes == 6 && masked_writes == 5);
    assert(!probes[0] && !probes[1]);
    assert(ports[0] == 0x1f6 && ports[5] == 0x1f5);
    assert(values[0] == 0xf1 && values[2] == 2);
    assert(values[3] == 0x56 && values[4] == 0x34 && values[5] == 0x12);

    reset(); covox_pio_opt_in = COVOX_PIO_COMPACT; covox_pio_trace = 1;
    assert(!ata_io(&ide,&drive,0x01123456,2));
    assert(!active && opened == 1 && closed == 1 && writes == 6 && !masked_writes);
    assert(!probes[0]);
    assert(!ata_set_timeout(&ide,100,0));
    assert(timeout_calls == 1 && probes[1] == 1 && finished_probes[1] == 1);

    reset(); drive.flags = 0;
    assert(!ata_io(&ide,&drive,1009,1)); /* cylinder 1, head 0, sector 2 */
    assert(values[0] == 0xb0 && values[3] == 2 && values[4] == 1 && !values[5]);
    assert(!active && opened == 1 && closed == 1 && !masked_writes);

    reset(); covox_pio_opt_in = 2;
    assert(!ata_io(&ide,&drive,1,1));
    assert(probes[0] == 1 && finished_probes[0] == 1 && masked_writes == 5);

    reset(); covox_pio_opt_in = COVOX_PIO_COMPACT; drive.xd.cmd = 0x30;
    assert(!ata_io(&ide,&drive,1,1));
    assert(opened == 1 && closed == 1 && masked_writes == 5 && probes[0] == 1);

    reset(); drive.xd.cmd = ATA_READ_PIO; fail_poll = 2;
    assert(ata_io(&ide,&drive,1,1) == -EIO);
    assert(!active && opened == 1 && closed == 1 && writes == 1 && warnings == 1);

    reset(); ide.irq_timeout = 1;
    assert(!ata_io(&ide,&drive,1,1));
    assert(!active && !opened && !closed && masked_writes == 6 && probes[0] == 1);
    puts("PASS: actual ATA compact task-file window, write/control paths, LBA/CHS, and poll error restoration");
    return 0;
}
"""
with tempfile.TemporaryDirectory() as directory:
    scratch = Path(directory)
    source_file = scratch / "test.c"
    program = scratch / "test"
    source_file.write_text(mock + setup + select + test)
    subprocess.run(["gcc", "-std=c99", "-O2", "-Wall", "-Wextra", "-Werror",
                    str(source_file), "-o", str(program)], check=True)
    subprocess.run([str(program)], check=True)
