#ifndef B386_PERF_H
#define B386_PERF_H
#include "pipeline.h"
/* Calibrate with independently measured elapsed ticks, same workload/clock.
 * Each candidate contains the worst of repeated measurements. Sizes must be
 * increasing; select smallest size whose remaining suffix meets margin. No
 * extrapolation; no clock/privileged instruction or automatic destructive test. */
struct perf_sample {g_u32 bytes,software,hardware;};
int perf_threshold(const struct perf_sample *,g_u32 n,g_u32 *out);
int perf_apply(struct p_queue *,const struct perf_sample *,g_u32,const struct perf_sample *,g_u32);
#endif
