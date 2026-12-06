#ifndef GFXABI_H
#define GFXABI_H
#include "pipeline.h"
/* Fixed-width i386 little-endian V1 wire layout: no pointers or native long.
 * Kernel copies user input into immutable, aligned kernel storage FIRST.
 * Caller holds one external lock for every queue/owner/VT/cursor/page operation.
 * No user-supplied physical addresses. Coordinates are surface-relative. */
#define A_VERSION 1u
struct a_cmd {g_u32 version,op,x,y,w,h,dx,dy,fg,bg,rop,transparent;int x0,y0,x1,y1;g_u8 payload[128];};
struct a_fence {g_u32 owner,generation,epoch,seq;};
struct a_session {struct p_queue *q;g_u32 owner,generation,claim_epoch,claim_seq;int direct;};
int a_init(struct a_session *,struct p_queue *);
int a_claim(struct a_session *,g_u32 owner,g_u32 *generation);
int a_release(struct a_session *,g_u32 owner,g_u32 generation);
int a_batch(struct a_session *,g_u32 owner,g_u32 generation,const struct a_cmd *,g_u32 count,struct a_fence *);
int a_status(const struct a_session *,g_u32 owner,g_u32 generation,struct a_fence);
int a_direct_begin(struct a_session *,g_u32 owner,g_u32 generation);
int a_direct_end(struct a_session *,g_u32 owner,g_u32 generation);
#endif
