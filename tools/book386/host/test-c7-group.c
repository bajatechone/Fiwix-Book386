#include <assert.h>
#include <stdio.h>
#define BR_PROCESSING 1
#define BR_COMPLETED 2
#define SAVE_FLAGS(f) ((f)=iflag)
#define CLI() (iflag=0)
#define RESTORE_FLAGS(f) (iflag=(f))
#define printk(...) ((void)0)
static unsigned iflag=1, wakes;
struct buffer {char *data;}; struct device {void *requests_queue;};
struct blk_request {int status,errno,dev,block,size,left;struct buffer *buffer;struct device *device;int(*fn)(int,int,char*,int);struct blk_request *next,*head_group;};
static int result(int d,int block,char *b,int n){(void)d;(void)b;(void)n;return block==1?-5:1024;}
static void wakeup(void*p){(void)p;assert(!iflag);wakes++;}
#include "queue.inc"
int main(void){struct buffer buf={0};struct device d={0};struct blk_request head={.left=2},b={.block=2,.buffer=&buf,.device=&d,.fn=result,.head_group=&head},a={.block=1,.buffer=&buf,.device=&d,.fn=result,.next=&b,.head_group=&head};d.requests_queue=&a;run_blk_request(&d);assert(head.errno==-5&&head.left==0&&a.status==2&&b.status==2&&!d.requests_queue&&wakes==1&&iflag);puts("PASS: grouped immediate error remains sticky across following success");return 0;}
