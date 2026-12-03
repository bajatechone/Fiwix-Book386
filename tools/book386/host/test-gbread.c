#include <assert.h>
#include <stdio.h>
#define BRF_NOBLOCK 1
#define BUFFER_VALID 1
#define BR_COMPLETED 2
#define PROC_UNINTERRUPTIBLE 2
struct device{int unused;};
struct buffer{int flags;};
struct blk_request{struct blk_request *next_group; struct buffer *buffer;int flags,dev,block,size,left,status,errno;};
static unsigned iflag=1, sleeps, mode;
#define SAVE_FLAGS(f) ((f)=iflag)
#define CLI() (iflag=0)
#define RESTORE_FLAGS(f) (iflag=(f))
static struct buffer buf;
static struct blk_request *group;
static struct buffer *getblk(int dev,int block,int size){return &buf;}
static void add_blk_request(struct blk_request *b){(void)b;}
static void run_blk_request(struct device *d){assert(!iflag);if(mode==0)group->left=0;}
static int sleep(struct blk_request *g,int state){assert(!iflag&&g==group&&state==PROC_UNINTERRUPTIBLE&&g->left);sleeps++;if(mode==1||sleeps==2)g->left=0;return 0;}
#include "gbread.inc"
int main(void){struct device d;struct blk_request a={0},g={0};group=&g;g.next_group=&a;
for(mode=0;mode<3;mode++){g.left=0;sleeps=0;assert(!gbread(&d,&g)&&!g.left&&iflag);assert(sleeps==mode);}
iflag=0;mode=0;g.left=0;assert(!gbread(&d,&g)&&!iflag);
puts("PASS: grouped I/O completion before sleep, completion during sleep, spurious wake, preserved IF state");}
