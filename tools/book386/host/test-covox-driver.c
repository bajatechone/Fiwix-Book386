/* Exercise the real driver using mocked CMOS, DAC and IRQ operations. */
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stddef.h>
#include <fcntl.h>
#include <string.h>
static int emergency_copy;
void covox_emergency_stop(void);
static void mock_copy(void *dest, const void *src, size_t n) { memcpy(dest,src,n); if(emergency_copy) { emergency_copy=0; covox_emergency_stop(); } }
#define COVOX_COPY mock_copy
#define HZ 100
#define OSCIL 1193182
#define PROC_INTERRUPTIBLE 1
#define CURRENT_TICKS (kstat.ticks)
struct kernel_stat {unsigned dummy[4],irqs,ticks;};
static struct kernel_stat kstat;
static struct {unsigned timeout;} proc;
#define current (&proc)
static void wakeup(void *address) {(void)address;}
static int interrupt_sleep=1, sleep_calls;
static int mock_sleep(void *address,int state) {(void)address;(void)state;sleep_calls++;return interrupt_sleep;}
#define sleep mock_sleep
#include "../covox.h"
#define MINOR(x) ((x)&255)
#define IS_SUPERUSER superuser
#define SAVE_FLAGS(f) ((f)=iflag?0x200U:0U)
#define CLI() (iflag=0)
#define STI() (iflag=1)
#define PIC_MASTER 0x20
#define PIC_SLAVE 0xa0
#define PIC_READ_IRR 0x0a
#define DATA 1
#define CASCADE_IRQ 2
#define RESTORE_FLAGS(f) (iflag=!!((f)&0x200U))
#define CHR_DEV 2
#define CMOS_STATA 10
#define CMOS_STATB 11
#define CMOS_STATC 12
#define CMOS_STATB_PIE 0x40
#define CMOS_STATB_AIE 0x20
#define CMOS_STATB_UIE 0x10
#define CMOS_STATB_SET 0x80
#define printk(...) ((void)0)
struct inode {unsigned rdev;};struct fd {int flags;};struct sigcontext {int dummy;};
struct interrupt {unsigned ticks;char *name;void (*handler)(int,struct sigcontext *);struct interrupt *next;};
struct fs_operations {int (*open)(struct inode *,struct fd *);int (*close)(struct inode *,struct fd *);int (*write)(struct inode *,struct fd *,const char *,size_t);int (*ioctl)(struct inode *,struct fd *,int,unsigned);};
struct device {char *name;int major;unsigned minors[8];struct fs_operations *ops;};
static struct interrupt *irq_table[16];static int superuser=1,iflag=1,unmasked,registered,dac_writes,dac,rtc_writes;
static unsigned char rtc[128]={ [10]=0x26,[11]=2 };
static int register_irq(int n,struct interrupt *p){assert(!iflag&&!irq_table[n]);irq_table[n]=p;return 0;}
static int unregister_irq(int n,struct interrupt *p){assert(!iflag&&irq_table[n]==p);irq_table[n]=0;return 0;}
static int register_device(int t,struct device *d){assert(t==CHR_DEV&&d->major==241);registered=1;return 0;}
static void disable_irq(int n){assert(n==8&&!iflag);unmasked=0;}
static void enable_irq(int n){assert(n==8&&!iflag);unmasked=1;}
static unsigned char cmos_read(unsigned n){unsigned char v=rtc[n];assert(!iflag);if(n==12)rtc[n]=0;return v;}
static void cmos_write(unsigned n,unsigned char v){assert(!iflag);rtc[n]=v;rtc_writes++;}
static unsigned char master_mask=0xf8, slave_mask=0xbe;
#define pic_master_mask master_mask
#define pic_slave_mask slave_mask
static unsigned char master_irr;
static unsigned int irr_reads;
static unsigned char inport_b(unsigned port){assert(!iflag&&port==PIC_MASTER);irr_reads++;return master_irr;}
static void outport_b(unsigned port,unsigned char v){assert(!iflag);if(port==PIC_MASTER){assert(v==PIC_READ_IRR);return;}if(port==0x21){master_mask=v;return;}if(port==0xa1){slave_mask=v;return;}assert(port==COVOX_PORT);dac=v;dac_writes++;}
static void pic_write_mask(int pic,unsigned char mask){outport_b(pic+DATA,mask);}
#include "../covox-driver.inc"
static void tick(unsigned status){assert(unmasked);rtc[12]=status;CLI();covox_irq(8,0);iflag=1;}
int main(void){struct inode i={241<<8};struct fd f={O_WRONLY},g={O_WRONLY};unsigned char b[]={0,123,255};
 covox_init();assert(registered&&irq_table[8]&&!rtc_writes&&!dac_writes&&!unmasked&&iflag);
 superuser=0;assert(covox_open(&i,&f)==-EPERM);superuser=1;assert(!covox_open(&i,&f)&&covox_open(&i,&g)==-EBUSY);assert(covox_ioctl(&i,&f,COVOX_START,0)==-EINVAL);
 assert(covox_ioctl(&i,&f,COVOX_RATE,8192)==8192);assert(covox_write(&i,&f,(const char *)b,3)==3);
 rtc[11]=0x22;assert(covox_ioctl(&i,&f,COVOX_START,0)==-EBUSY&&!rtc_writes&&!dac_writes);rtc[11]=2;
 assert(!covox_ioctl(&i,&f,COVOX_FAST,0));
 assert(!covox_ioctl(&i,&f,COVOX_START,0)&&!covox_fast_active&&rtc[10]==0x23&&rtc[11]==0x42&&unmasked&&dac==128);
 tick(0x10);assert(!pcm.tail);tick(0x40);assert(dac==0);tick(0x40);assert(dac==123);tick(0x40);assert(dac==255&&pcm.tail==3);tick(0x40);assert(dac==128&&pcm.underrun==1);
 assert(!covox_ioctl(&i,&f,COVOX_END,0));tick(0x40);assert(pcm.underrun==1);assert(covox_write(&i,&f,(const char *)b,3)==-EINVAL);
 assert(!covox_ioctl(&i,&f,COVOX_DRAIN,0));
 assert(!covox_close(&i,&f)&&rtc[10]==0x26&&rtc[11]==2&&!unmasked&&dac==128&&iflag);
 assert(!covox_open(&i,&g)&&!pcm.tail&&!pcm.underrun&&!pcm.eof);assert(covox_write(&i,&g,(const char *)b,3)==3);assert(!covox_ioctl(&i,&g,COVOX_START,0)&&covox_fast_active);assert(covox_ioctl(&i,&g,COVOX_FAST,0)==-EBUSY);
 assert(!covox_ioctl(&i,&g,COVOX_WAIT,0));
 assert(!covox_ioctl(&i,&g,COVOX_END,0));
 assert(covox_ioctl(&i,&g,COVOX_DRAIN,0)==-EINTR&&proc.timeout==0&&!wait_drain);
 interrupt_sleep=0;sleep_calls=0;assert(covox_ioctl(&i,&g,COVOX_DRAIN,0)==-EIO&&sleep_calls==3&&proc.timeout==0&&!wait_drain);
 assert(!covox_close(&i,&g)&&!covox_fast_active);
 /* Simulate one newly available byte per write attempt. The old policy
  * would return a positive short count forever and never let the client sleep. */
 {static unsigned char chunk[COVOX_CHUNK];unsigned int j;
  assert(!covox_open(&i,&f));
  for(j=0;j<COVOX_CAPACITY/COVOX_CHUNK;j++)assert(covox_write(&i,&f,(const char *)chunk,COVOX_CHUNK)==COVOX_CHUNK);
  assert(!covox_ioctl(&i,&f,COVOX_START,0));
  for(j=0;j<100;j++){tick(0x40);assert(covox_write(&i,&f,(const char *)chunk,COVOX_CHUNK)==-EAGAIN);}
  assert(covox_used(&pcm)==COVOX_CAPACITY-100&&pcm.tail==100);
  interrupt_sleep=1;sleep_calls=0;assert(covox_ioctl(&i,&f,COVOX_WAIT,0)==-EINTR&&sleep_calls==1);
  for(j=100;j<COVOX_CAPACITY-COVOX_WATERMARK;j++)tick(0x40);
  assert(!covox_ioctl(&i,&f,COVOX_WAIT,0));
  assert(covox_write(&i,&f,(const char *)chunk,COVOX_CHUNK)==COVOX_CHUNK);
  assert(covox_used(&pcm)==COVOX_WATERMARK+COVOX_CHUNK&&!pcm.underrun);
  assert(!covox_close(&i,&f));
  puts("PASS: high-rate refill backpressure rejects tiny writes, permits bounded wait and bulk refill");
 }
 assert(!covox_open(&i,&f));
 assert(!covox_ioctl(&i,&f,COVOX_FAST,0));
 assert(covox_ioctl(&i,&f,COVOX_TRACE,1)==-EINVAL&&!covox_trace);
 assert(!covox_ioctl(&i,&f,COVOX_FAST,1));
 assert(!covox_ioctl(&i,&f,COVOX_TRACE,1));
 assert(covox_ioctl(&i,&f,COVOX_FAST,0)==-EINVAL&&fast_mode);
 assert(covox_ioctl(&i,&f,COVOX_RATE,8192)==8192);
 assert(covox_write(&i,&f,(const char *)b,3)==3);
 /* Defensive start check even if an inconsistent state is forced. */
 fast_mode=0;assert(covox_ioctl(&i,&f,COVOX_START,0)==-EINVAL&&!pcm.running);fast_mode=1;
 assert(!covox_ioctl(&i,&f,COVOX_START,0)&&covox_fast_active);
 assert(covox_ioctl(&i,&f,COVOX_TRACE,0)==-EBUSY);
 assert(!covox_close(&i,&f));
 assert(!covox_open(&i,&f)&&!covox_trace&&fast_mode);
 assert(!covox_close(&i,&f));puts("PASS: generic plus trace rejected in both orders and at start; fast trace lifecycle");
 /* PIT arms at an existing logical timer boundary, without touching RTC. */
 assert(!covox_open(&i,&f));assert(!covox_ioctl(&i,&f,COVOX_CLOCK,1));
 assert(covox_ioctl(&i,&f,COVOX_FAST,0)==-EINVAL);
 assert(covox_ioctl(&i,&f,COVOX_TRACE,1)==-EINVAL);
 assert(covox_ioctl(&i,&f,COVOX_RATE,22050)==22050);
 assert(covox_ioctl(&i,&f,COVOX_DIVISOR,0)==54);
 assert(covox_write(&i,&f,(const char *)b,3)==3);
 {int old_rtc=rtc_writes;
 assert(!covox_ioctl(&i,&f,COVOX_START,0)&&covox_pit_state==COVOX_PIT_ARM);
 assert(rtc_writes==old_rtc&&!covox_fast_active);
 assert(covox_ioctl(&i,&f,COVOX_CLOCK,0)==-EBUSY);
 assert(!covox_close(&i,&f)&&covox_pit_state==COVOX_PIT_IDLE);
 assert(!covox_open(&i,&f)&&!pit_mode);
 assert(!covox_ioctl(&i,&f,COVOX_CLOCK,1));
 assert(covox_write(&i,&f,(const char *)b,3)==3);
 assert(!covox_ioctl(&i,&f,COVOX_START,0));
 covox_pit_state=COVOX_PIT_PLAY; /* boundary transition tested in asm fixture */
 assert(!covox_close(&i,&f)&&covox_pit_state==COVOX_PIT_TAIL&&dac==128&&rtc_writes==old_rtc);
 assert(!covox_open(&i,&f)); assert(!covox_ioctl(&i,&f,COVOX_CLOCK,1));
 assert(covox_write(&i,&f,(const char *)b,3)==3);
 assert(covox_ioctl(&i,&f,COVOX_START,0)==-EBUSY);
 assert(!covox_close(&i,&f)); covox_pit_state=COVOX_PIT_IDLE;
 }
 assert(!covox_open(&i,&f)); pcm.head=pcm.tail=0x7ffffffeU;
 assert(covox_write(&i,&f,(const char *)b,3)==-EFBIG);
 assert(covox_write(&i,&f,(const char *)b,1)==1);
 assert(!covox_ioctl(&i,&f,COVOX_START,0));tick(0x40);
 assert(covox_ioctl(&i,&f,COVOX_PLAYED,0)==0x7fffffff);
 assert(covox_write(&i,&f,(const char *)b,1)==-EFBIG);
 assert(!covox_close(&i,&f));
 /* Stop discards only pending bytes, preserving played count and safe index. */
 assert(!covox_open(&i,&f));assert(covox_write(&i,&f,(const char *)b,3)==3);
 assert(!covox_ioctl(&i,&f,COVOX_START,0));tick(0x40);
 assert(!covox_ioctl(&i,&f,COVOX_STOP,0)&&pcm.head==pcm.tail&&pcm.tail==1);
 assert(covox_write(&i,&f,(const char *)b,3)==3);
 assert(!covox_ioctl(&i,&f,COVOX_START,0));tick(0x40);assert(dac==0&&pcm.tail==2);
 assert(!covox_close(&i,&f));
 /* C7B independent logical-tick watchdog: no waiter is present. */
 assert(!covox_open(&i,&f));assert(covox_write(&i,&f,(const char *)b,3)==3);
 kstat.ticks=100;assert(!covox_ioctl(&i,&f,COVOX_START,0));
 kstat.ticks=299;covox_timer_tick();assert(pcm.running&&!stream_fault);
 kstat.ticks=300;covox_timer_tick();assert(!pcm.running&&!unmasked&&dac==128);
 assert(covox_ioctl(&i,&f,COVOX_FAULT,0)==COVOX_FAULT_CLOCK);
 assert(covox_write(&i,&f,(const char *)b,3)==-EIO);
 assert(covox_ioctl(&i,&f,COVOX_START,0)==-EIO);
 assert(covox_ioctl(&i,&f,COVOX_WAIT,0)==-EIO);
 assert(!covox_close(&i,&f));
 assert(!covox_open(&i,&f)&&!stream_fault);
 assert(covox_write(&i,&f,(const char *)b,3)==3);assert(!covox_ioctl(&i,&f,COVOX_START,0));
 tick(0x40);tick(0x40);tick(0x40);kstat.ticks=301;covox_timer_tick();
 kstat.ticks=500;covox_timer_tick();assert(pcm.running);
 kstat.ticks=501;covox_timer_tick();assert(!pcm.running&&stream_fault==COVOX_FAULT_STARVED);
 assert(!covox_close(&i,&f));
 assert(!covox_open(&i,&f)&&!stream_fault);
 assert(covox_write(&i,&f,(const char *)b,3)==3);assert(!covox_ioctl(&i,&f,COVOX_START,0));
 assert(!covox_ioctl(&i,&f,COVOX_END,0));tick(0x40);tick(0x40);tick(0x40);
 kstat.ticks=1000;covox_timer_tick();kstat.ticks=2000;covox_timer_tick();assert(pcm.running&&!stream_fault);
 assert(!covox_close(&i,&f));
 puts("PASS: independent clock/producer stall recovery, sticky fault, EOF and reopen");
 puts("PASS: bounded monotonic positions, discard/restart and scalar ioctl limit");
 puts("PASS: PIT configuration, RTC isolation, arm cancellation, tail restoration request, and option validation");
 puts("PASS: real driver mocked boot, permissions, RTC conflict, IRQ acknowledgment, sample output, EOF and register restoration");/* Emergency during the unpublished producer copy must never republish data. */
 assert(!covox_open(&i,&f));
 assert(covox_write(&i,&f,(const char *)b,3)==3);
 assert(!covox_ioctl(&i,&f,COVOX_START,0));
 emergency_copy=1;
 assert(covox_write(&i,&f,(const char *)b,3)==-EIO);
 assert(stream_fault==COVOX_FAULT_EMERGENCY&&!pcm.running&&!covox_used(&pcm)&&!writer_busy&&dac==128&&!unmasked);
 assert(!covox_close(&i,&f));assert(!covox_open(&i,&g));assert(!stream_fault);assert(!covox_close(&i,&g));
 puts("PASS: emergency abort during in-flight copy, sticky fault and reopen");
 assert(!covox_open(&i,&f));assert(!covox_pio_begin());
 assert(!covox_ioctl(&i,&f,COVOX_PIO_WINDOW,1));
 assert(!covox_ioctl(&i,&f,COVOX_CLOCK,1));
 assert(!covox_ioctl(&i,&f,COVOX_CLOCK,0));
 assert(covox_ioctl(&i,&f,COVOX_FAST,0)==-EINVAL);
 assert(covox_write(&i,&f,(const char *)b,3)==3);
 assert(!covox_ioctl(&i,&f,COVOX_START,0));
 assert(covox_ioctl(&i,&f,COVOX_PIO_WINDOW,0)==-EBUSY);
 assert(!covox_pio_begin()&&iflag); CLI();
 {unsigned cookie; unsigned char m=master_mask,s=slave_mask;
  slave_mask|=1;assert(!covox_pio_begin()&&!iflag);slave_mask=s;
  master_mask|=4;assert(!covox_pio_begin()&&!iflag);master_mask=m;
  cookie=covox_pio_begin();assert(cookie&&iflag&&master_mask==0xfb&&slave_mask==0xfe);
  covox_interrupt.ticks+=3;covox_pio_end(cookie);
  assert(!iflag&&master_mask==m&&slave_mask==s);
  assert(covox_pio_windows==1&&covox_pio_irqs==3);
  covox_pio_end(0);assert(!iflag&&master_mask==m&&slave_mask==s);STI();
 }
 assert(!covox_close(&i,&f));assert(!covox_open(&i,&g));assert(!covox_pio_opt_in&&!covox_pio_windows&&!covox_pio_irqs);assert(!covox_close(&i,&g));
 puts("PASS: RTC-only PIO window opt-in, mask and IF restoration, masked IRQ rejection, counters and reopen");
 assert(!covox_open(&i,&f));assert(!covox_ioctl(&i,&f,COVOX_CLOCK,1));
 assert(!covox_ioctl(&i,&f,COVOX_PIO_WINDOW,1));assert(covox_ioctl(&i,&f,COVOX_RATE,22050)==22050);
 assert(covox_write(&i,&f,(const char *)b,3)==3);assert(!covox_ioctl(&i,&f,COVOX_START,0));
 CLI();assert(!covox_pio_begin()); /* ARM cannot nest */
 covox_pit_state=COVOX_PIT_PLAY;
 {unsigned cookie;unsigned char m=master_mask,s=slave_mask;
  master_mask|=1;assert(!covox_pio_begin()&&!iflag);master_mask=m;
  cookie=covox_pio_begin();assert(cookie&&iflag&&covox_pio_pit_active&&master_mask==0xfe&&slave_mask==0xff);
  assert(!covox_pio_begin());covox_pit_irqs+=7;covox_pit_deferred_entries=2;covox_pio_end(cookie);
  assert(!iflag&&!covox_pio_pit_active&&master_mask==m&&slave_mask==s);
  assert(covox_pio_windows==1&&covox_pio_irqs==7&&covox_ioctl(&i,&f,COVOX_PIT_DEFERRED,0)==2);
  covox_pit_state=COVOX_PIT_TAIL;assert(!covox_pio_begin());STI();
 }
 assert(!covox_close(&i,&f));covox_pit_state=COVOX_PIT_IDLE;
 puts("PASS: PIT-only PIO mask/IF restoration, ARM/TAIL and masked IRQ rejection, counters");
 assert(!covox_open(&i,&f));assert(!covox_ioctl(&i,&f,COVOX_CLOCK,1));
 assert(covox_ioctl(&i,&f,COVOX_PIO_WINDOW,4)==-EINVAL);
 assert(!covox_ioctl(&i,&f,COVOX_PIO_WINDOW,2));
 assert(covox_write(&i,&f,(const char *)b,3)==3);assert(!covox_ioctl(&i,&f,COVOX_START,0));
 CLI();assert(!covox_pio_begin_extended());covox_pit_state=COVOX_PIT_PLAY;
 {unsigned cookie;unsigned char m=master_mask,s=slave_mask;
  master_mask|=1;assert(!covox_pio_begin_extended()&&!iflag);master_mask=m;
  cookie=covox_pio_begin_extended();assert(cookie&&iflag&&covox_pio_pit_active&&master_mask==0xfe&&slave_mask==s);
  assert(!covox_pio_begin_extended());covox_pit_irqs+=9;covox_pio_end(cookie);
  assert(!iflag&&!covox_pio_pit_active&&master_mask==m&&slave_mask==s);
  assert(covox_pio_ext_windows==1&&covox_pio_ext_irqs==9&&covox_pio_irqs==9);
  assert(covox_ioctl(&i,&f,COVOX_PIO_EXT_WINDOWS,0)==1&&covox_ioctl(&i,&f,COVOX_PIO_EXT_IRQS,0)==9);
  covox_pit_state=COVOX_PIT_TAIL;assert(!covox_pio_begin_extended());STI();
 }
 assert(!covox_close(&i,&f));covox_pit_state=COVOX_PIT_IDLE;
 assert(!covox_open(&i,&g));assert(!covox_pio_ext_windows&&!covox_pio_ext_irqs);assert(!covox_close(&i,&g));
 puts("PASS: expanded PIT window, unchanged slave mask, nested IRQ accounting, reset and guards");
 assert(!covox_open(&i,&f));
 assert(covox_ioctl(&i,&f,COVOX_PIO_WINDOW,COVOX_PIO_COMPACT)==-EINVAL);
 assert(covox_ioctl(&i,&f,COVOX_PIO_TRACE,1)==-EINVAL);
 assert(!covox_ioctl(&i,&f,COVOX_CLOCK,1));
 assert(!covox_ioctl(&i,&f,COVOX_PIO_WINDOW,COVOX_PIO_COMPACT));
 assert(covox_ioctl(&i,&f,COVOX_CLOCK,0)==-EINVAL);
 assert(!covox_ioctl(&i,&f,COVOX_PIO_TRACE,1));
 assert(covox_write(&i,&f,(const char *)b,3)==3);
 assert(!covox_ioctl(&i,&f,COVOX_START,0));
 assert(covox_ioctl(&i,&f,COVOX_PIO_TRACE,0)==-EBUSY);
 CLI();
 assert(!covox_pio_begin_taskfile()&&!covox_pio_expanded_playing());
 covox_pit_state=COVOX_PIT_PLAY;
 assert(covox_pio_expanded_playing());
 {unsigned int j,cookie;unsigned char m=master_mask,s=slave_mask;
  cookie=covox_pio_begin_taskfile();
  assert(cookie&&iflag&&master_mask==0xfe&&slave_mask==s);
  assert(!covox_pio_probe_begin(COVOX_PIO_PROBE_TIMEOUT)&&!irr_reads);
  covox_pio_end(cookie);
  assert(!iflag&&master_mask==m&&slave_mask==s&&covox_pio_taskfile_windows==1);
  for(j=0;j<31;j++) assert(!covox_pio_probe_begin(COVOX_PIO_PROBE_TIMEOUT));
  assert(!irr_reads);
  cookie=covox_pio_probe_begin(COVOX_PIO_PROBE_TIMEOUT);
  assert(cookie&&irr_reads==1);master_irr=1;
  covox_pio_probe_end(COVOX_PIO_PROBE_TIMEOUT,cookie);
  assert(irr_reads==2&&covox_pio_probes[COVOX_PIO_PROBE_TIMEOUT].sampled==1);
  assert(!covox_pio_probes[COVOX_PIO_PROBE_TIMEOUT].pending_before);
  assert(covox_pio_probes[COVOX_PIO_PROBE_TIMEOUT].newly_pending==1);
  for(j=0;j<31;j++) assert(!covox_pio_probe_begin(COVOX_PIO_PROBE_TIMEOUT));
  cookie=covox_pio_probe_begin(COVOX_PIO_PROBE_TIMEOUT);
  covox_pio_probe_end(COVOX_PIO_PROBE_TIMEOUT,cookie);
  assert(covox_pio_probes[COVOX_PIO_PROBE_TIMEOUT].pending_before==1);
  assert(covox_pio_probes[COVOX_PIO_PROBE_TIMEOUT].newly_pending==1);
  assert(!iflag&&master_mask==m&&slave_mask==s);
 }
 STI();
 assert(!covox_close(&i,&f));covox_pit_state=COVOX_PIT_IDLE;
 assert(!covox_open(&i,&g));assert(!covox_pio_trace&&!covox_pio_taskfile_windows);
 assert(!covox_pio_probes[COVOX_PIO_PROBE_TIMEOUT].sampled);assert(!covox_close(&i,&g));
 puts("PASS: compact PIT task-file window and separately gated PIC pending probes");
 return 0;}
