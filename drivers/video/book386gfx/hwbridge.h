#ifndef HWBRIDGE_H
#define HWBRIDGE_H
#include "hwprofile.h"
#include "pipeline.h"
/* Exclusive display ownership and serialization must be supplied by caller.
 * Verified means verified by integrator, not established by this library.
 * The stable mask is a bit per register offset from 0x20. Status/start/reset
 * (0x31) can NEVER be cached. This is a provisional GD542x command interface. */
struct h_bridge {struct h_dev *dev; struct g_io raw; g_u32 stable,valid; g_u8 shadow[19]; int enabled;};
int hb_init(struct h_bridge *,struct h_dev *,struct g_io,g_u32 stable,int verified,struct g_io *);
void hb_invalidate(struct h_bridge *);
int hb_pipeline_init(struct h_bridge *,struct g_engine *,struct p_queue *,struct g_bank,struct g_surface,g_u32 timeout,g_u32 ropmask,const g_u8 codes[16]);
/* Configuration lease: queue must be drained; no cursor, no direct owner.
 * Only non-mode reversible register operations. Rebuild/reinitialize after
 * geometry changes. All access must flow through the same external lock. */
int hb_config(struct h_bridge *,struct p_queue *,const struct h_patch *,g_u32 n);
#endif
