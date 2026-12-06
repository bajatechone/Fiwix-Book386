#include "aperture.h"
static int select_bank(void *v,g_u32 b){struct p_aperture *a=v;return a->select_bank(a->ctx,b);}
/* Non-overlapping RAM/aperture ranges only. The selector must not change the
 * mapping concurrently. Align the aperture side, use only verified widths.
 * DF remains clear (i386 C ABI). No interrupts disabled while copying. */
static void transfer(g_u8 *dst,const g_u8 *src,g_u32 n,g_u32 width,int write){g_u32 lead,words;const g_u8 *ap=write?dst:src;lead=(0u-(g_u32)(unsigned long)ap)&(width-1);if(lead>n)lead=n;n-=lead;__asm__ volatile("cld; rep movsb":"+D"(dst),"+S"(src),"+c"(lead)::"memory","cc");words=n/width;n%=width;if(width==4)__asm__ volatile("rep movsl":"+D"(dst),"+S"(src),"+c"(words)::"memory","cc");else if(width==2)__asm__ volatile("rep movsw":"+D"(dst),"+S"(src),"+c"(words)::"memory","cc");else n=words;__asm__ volatile("rep movsb":"+D"(dst),"+S"(src),"+c"(n)::"memory","cc");}
static int read_bank(void *v,g_u32 off,g_u8 *dst,g_u32 n){struct p_aperture *a=v;if(off>a->bytes||n>a->bytes-off||(!dst&&n))return -1;if(n)transfer(dst,a->window+off,n,a->width,0);return 0;}
static int write_bank(void *v,g_u32 off,const g_u8 *src,g_u32 n){struct p_aperture *a=v;if(off>a->bytes||n>a->bytes-off||(!src&&n))return -1;if(n)transfer(a->window+off,src,n,a->width,1);return 0;}
int p_aperture_bank(struct p_aperture *a,g_u32 vram,g_u32 gran,g_u32 maxbank,struct g_bank *out){if(!a||!out||!a->window||!a->bytes||!a->select_bank||!vram||!gran||gran>a->bytes||(a->width!=1&&a->width!=2&&a->width!=4))return G_BAD;*out=(struct g_bank){a,vram,a->bytes,gran,maxbank,select_bank,read_bank,write_bank};return G_OK;}
