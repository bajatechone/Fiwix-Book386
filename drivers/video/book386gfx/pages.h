#ifndef PAGES_H
#define PAGES_H
#include "pipeline.h"
/* Caller owns both complete pages and serializes all access. Cache and cursor reservations must be disjoint from both pages. Callback takes byte address; G_PENDING means no change,
 * G_OK means latched, any other result means display state is uncertain. */
struct p_pages { struct p_queue *q; g_u32 front,back; void *ctx; int (*latch)(void *,g_u32); int active; };
int p_pages_init(struct p_pages *,struct p_queue *,g_u32 back,g_u32 alignment,void *,int (*)(void *,g_u32));
int p_present(struct p_pages *);
int p_pages_close(struct p_pages *,g_u32 original);
#endif
