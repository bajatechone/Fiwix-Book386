#define PAGE_OFFSET 0xc0000000U
#define PAGE_MASK (~4095U)
#define OLD(addr) (addr < PAGE_OFFSET ? addr + PAGE_OFFSET : addr)
#define P2V(addr) ((addr) < PAGE_OFFSET ? (addr) + PAGE_OFFSET : (addr))
int main(void) {
 unsigned int d=0x39007U,i;
 if(OLD(d & PAGE_MASK)!=0x39000U) return 1;
 if(P2V(d & PAGE_MASK)!=0xc0039000U) return 2;
 if(P2V(d & PAGE_MASK)+0x120U != 0xc0039120U) return 3;
 for(i=0;i<4096;i++) {
  d=(i<<12)|7;
  if(P2V(d & PAGE_MASK)!=PAGE_OFFSET+(i<<12)) return 4;
  if(P2V(PAGE_OFFSET+(i<<12))!=PAGE_OFFSET+(i<<12)) return 5;
 }
 return 0;
}
