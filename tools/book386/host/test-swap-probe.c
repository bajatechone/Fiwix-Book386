/* Mock asynchronous block queue: no actual disk accesses. */
#define PAGE_SIZE 4096U
#define NULL ((void*)0)
#define MKDEV(a,b) (((a)<<8)|(b))
#define MAJOR(d) ((d)>>8)
#define MINOR(d) ((d)&255)
#define BLK_DEV 1
#define PROC_UNINTERRUPTIBLE 1
#define BR_COMPLETED 2
static unsigned int iflag=1;
#define SAVE_FLAGS(f) ((f)=iflag)
#define CLI() (iflag=0)
#define RESTORE_FLAGS(f) (iflag=(f))
struct buffer { unsigned short dev; unsigned int block; int size; char *data; };
struct ops { int (*read_block)(unsigned short,unsigned int,char *,int); int (*write_block)(unsigned short,unsigned int,char *,int); };
struct device { unsigned int *device_data; struct ops *ops; };
struct blk_request { unsigned short dev; unsigned int block; int size; struct device *device; struct buffer *buffer; int (*fn)(unsigned short,unsigned int,char *,int); int status,errno; };
static struct { int rootdev; } kparms={0x302};
static unsigned int cap[256], writes, reads, allocated, absent, fail_io;
static unsigned char arena[4096] __attribute__((aligned(4096))), disk[4][4096];
static struct blk_request *pending;
static void *memset_b(void *v,int val,unsigned int n){unsigned char *p=v;while(n--)*p++=val;return v;}
static void copy(char *d,const char *s,unsigned int n){while(n--)*d++=*s++;}
static int diskindex(unsigned int b){return b==0?0:b==1?1:b==8192?2:b==16383?3:-1;}
static int rd(unsigned short dev,unsigned int b,char *p,int n){int i=diskindex(b);reads++;if(fail_io||i<0||dev!=0x341||n!=4096)return -1;copy(p,(char*)disk[i],n);return n;}
static int wr(unsigned short dev,unsigned int b,char *p,int n){int i=diskindex(b);if(i<=0||dev!=0x341||n!=4096)return -1;writes++;copy((char*)disk[i],p,n);return n;}
static struct ops fops={rd,wr};static struct device dev={cap,&fops};
static struct device *get_device(int a,int b){return a==1&&b==0x341&&!absent?&dev:NULL;}
static unsigned int kmalloc(unsigned int n){if(n!=4096||allocated)return 0;allocated=1;return (unsigned int)arena;}
static void kfree(unsigned int a){if(a==(unsigned int)arena)allocated=0;}
static void add_blk_request(struct blk_request *r){pending=r;}
static void run_blk_request(struct device *d){(void)d;}
static void sleep(void *r,int state){struct blk_request *q=r;(void)state;if(q!=pending)return;q->errno=q->fn(q->dev,q->block,q->buffer->data,q->size);q->status=BR_COMPLETED;pending=NULL;}
static void printk(const char *s,...){(void)s;}
#include "../swap-probe.inc"
int main(void){static const char m[]=PERF_SWAP_MAGIC;cap[65]=65536;
 absent=1;perf_swap_probe();if(reads||writes||allocated)return 1;absent=0;
 kparms.rootdev=0x341;perf_swap_probe();if(reads||writes)return 2;kparms.rootdev=0x302;
 perf_swap_probe();if(perf_swap_probe_status!=2||writes||allocated)return 3;
 copy((char*)disk[0],m,sizeof(m));disk[1][0]=1;perf_swap_probe();if(perf_swap_probe_status!=-1||writes||allocated)return 4;disk[1][0]=0;
 perf_swap_probe();if(perf_swap_probe_status!=1||writes!=3||allocated||!iflag)return 5;
 perf_swap_probe();if(perf_swap_probe_status!=1||writes!=6||allocated||!iflag)return 6;
 fail_io=1;perf_swap_probe();if(perf_swap_probe_status!=-1||writes!=6||allocated||!iflag)return 7;return 0;}
