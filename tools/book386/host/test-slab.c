/* Freestanding i386 host test, mocks page allocator and interrupt state. */
#define PAGE_SIZE 4096U
#define PAGE_MASK (~(PAGE_SIZE-1))
#define NULL ((void*)0)
static unsigned int iflag=1;
#define SAVE_FLAGS(f) ((f)=iflag)
#define CLI() (iflag=0)
#define RESTORE_FLAGS(f) (iflag=(f))
struct buffer { unsigned short dev; unsigned int block; int size, flags; char *data; unsigned int mark; struct buffer *prev,*next,*prev_hash,*next_hash,*prev_free,*next_free,*prev_dirty,*next_dirty,*firstborn,*next_sibling; };
static unsigned char pool[64][PAGE_SIZE] __attribute__((aligned(PAGE_SIZE)));
static unsigned char used[64]; static unsigned int npage, fail;
static unsigned int kmalloc(unsigned int size){unsigned int i;if(size!=PAGE_SIZE||fail)return 0;for(i=0;i<64;i++)if(!used[i]){used[i]=1;npage++;return (unsigned int)pool[i];}return 0;}
#ifdef NATIVE_TEST
extern void exit(int);
static void die(int code){exit(code);}
#else
static void die(int code){__asm__ volatile("int $0x80"::"a"(1),"b"(code):"memory");for(;;){}}
#endif
static void kfree(unsigned int a){unsigned int i=(a-(unsigned int)pool)/PAGE_SIZE;if(i>=64||!used[i]||(a&4095))die(9);used[i]=0;npage--;}
#include "../buffer-slab.inc"
static struct buffer *ptr[1500];
#ifdef NATIVE_TEST
int main(void){
#else
void _start(void){
#endif
unsigned int i,j,p,o,seed=17,count=0; if(sizeof(void*)==4 && (sizeof(struct buffer)!=64||PERF_SLAB_SLOTS!=63))die(1);
 for(i=0;i<1500;i++){ptr[i]=perf_buffer_alloc();if(!ptr[i]||!iflag)die(2);ptr[i]->block=i+1;}
 perf_buffer_slab_stats(&p,&o);if(p!=(1500+PERF_SLAB_SLOTS-1)/PERF_SLAB_SLOTS||o!=1500||npage!=p)die(3);
 for(i=0;i<1500;i++)if(ptr[i]->block!=i+1)die(4);
 for(i=0;i<1500;i+=2){perf_buffer_free(ptr[i]);ptr[i]=0;}
 for(i=0;i<1500;i+=2){ptr[i]=perf_buffer_alloc();if(!ptr[i])die(5);ptr[i]->block=i+1;}
 for(i=0;i<1500;i++){if(ptr[i]->block!=i+1)die(6);perf_buffer_free(ptr[i]);ptr[i]=0;}
 if(npage||perf_partial||perf_slab_objects)die(7);
 fail=1;if(perf_buffer_alloc()||!iflag)die(8);fail=0;
 for(i=0;i<100000;i++){seed=seed*1664525U+1013904223U;j=(seed>>16)%1500;
 if(ptr[j]){if(ptr[j]->block!=j+1)die(10);perf_buffer_free(ptr[j]);ptr[j]=0;count--;}else{ptr[j]=perf_buffer_alloc();if(!ptr[j])die(11);ptr[j]->block=j+1;count++;}
 if(perf_slab_objects!=count||perf_slab_pages!=npage||!iflag)die(12);}
 for(i=0;i<1500;i++)if(ptr[i])perf_buffer_free(ptr[i]);if(npage||perf_slab_objects||perf_partial)die(13);die(0);}
