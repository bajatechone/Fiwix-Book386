#!/usr/bin/env python3
"""Compile the actual expanded-window ATA scopes with mocked hardware."""
import subprocess,sys,tempfile
from pathlib import Path
root=Path(sys.argv[1]).resolve()
a=(root/'drivers/block/ata.c').read_text();h=(root/'drivers/block/ata_hd.c').read_text()
select=a[a.index('static int ata_select_drv_poll('):a.index('struct ide *get_ide_controller(',a.index('static int ata_select_drv_poll('))]
read=h[h.index('static int pio_read_end('):h.index('static int pio_write(',h.index('static int pio_read_end('))]
pre=r'''
#include <assert.h>
#include <stdio.h>
#include <errno.h>
#define MAX_IDE_ERR 3
#define ATA_DRVHD 6
#define ATA_STATUS 7
#define ATA_DATA 0
#define ATA_STAT_ERR 1
#define ATA_STAT_RDY 0x40
#define ATA_STAT_DRQ 8
#define ATA_HD_SECTSIZE 512
#define GET_DRIVE_NUM(x) 0
#define MAJOR(x) 3
#define MINOR(x) 0
struct ata_drv { const char *dev_name; struct {void (*copy_read_fn)(int,void *,int);int copy_raw_factor;} xfer;};
struct ide {int base,irq_timeout;struct ata_drv drive[1];};
struct xfer_data {int dev,block,offset,nrsectors,sectors_to_io,count,datalen;char *buffer;};
static int active,expanded,mode,opened,ended,reads,polls,selected,continuations,errors;
static unsigned int covox_pio_begin_extended(void){if(!expanded)return 0;assert(!active);active=1;opened++;return 2;}
static unsigned int covox_pio_begin(void){if(!expanded)return 0;assert(!active);active=1;opened++;return 1;}
static void covox_pio_end(unsigned c){if(c){assert(active);active=0;ended++;}}
static int ata_wait_nobusy(struct ide *i){(void)i;polls++;return mode==1?1:0;}
static void outport_b(int p,int v){(void)p;(void)v;selected++;}
static void ata_wait400ns(struct ide *i){(void)i;}
static int inport_b(int p){(void)p;return mode==2?0:ATA_STAT_RDY|ATA_STAT_DRQ;}
#define printk(...) do {assert(!active);errors++;} while(0)
static void ata_error(struct ide *i,int s){(void)i;(void)s;assert(!active);}
static void copy_read(int p,void *b,int n){(void)p;(void)b;assert(n==256);reads++;}
static int pio_read(struct ide *i,struct ata_drv *d,struct xfer_data *x){(void)i;(void)d;(void)x;assert(!active);continuations++;return 0;}
'''
post=r'''
int main(void){char buf[1024];struct ide i={0,0,{{"hd",{copy_read,2}}}};struct xfer_data x={0,0,0,1,1,0,512,buf};
 expanded=1;assert(!ata_select_drv(&i,0,0,0));assert(!active&&opened==1&&ended==1&&selected==1);
 mode=1;assert(ata_select_drv(&i,0,0,0)==1);assert(!active&&opened==2&&ended==2&&selected==1);
 assert(pio_read_end(&i,&x)==-EIO);assert(!active&&opened==3&&ended==3&&!reads&&errors);
 mode=0;assert(pio_read_end(&i,&x)==512);assert(!active&&opened==4&&ended==4&&reads==1);
 x.count=0;x.sectors_to_io=2;assert(!pio_read_end(&i,&x));assert(!active&&opened==5&&ended==5&&continuations==1);
 i.irq_timeout=1;mode=2;assert(pio_read_end(&i,&x)==-EIO);assert(opened==5&&ended==5&&!active);
 mode=0;assert(pio_read_end(&i,&x)==1024);assert(opened==5&&ended==5&&!active&&reads==3);
 assert(!ata_select_drv(&i,0,0,0));assert(opened==5&&ended==5&&!active);
 i.irq_timeout=0;expanded=0;assert(!ata_select_drv(&i,0,0,0));assert(opened==5&&ended==5&&!active);
 puts("PASS actual ATA select/read scopes: success, error, timeout, next-sector continuation and disabled path");return 0;}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.c').write_text(pre+select+read+post);subprocess.run(['gcc','-std=c99','-O2','-Wall','-Wextra','-Werror',str(p/'test.c'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
