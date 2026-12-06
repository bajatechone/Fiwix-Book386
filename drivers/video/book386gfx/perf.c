#include "perf.h"
/* Require hardware at least 12.5% faster in elapsed time at every sampled
 * size >= threshold. A slow outlier conservatively raises the threshold. */
int perf_threshold(const struct perf_sample *s,g_u32 n,g_u32 *out){g_u32 i,t=~0u;if(!s||!out||!n||n>32)return G_BAD;for(i=0;i<n;i++)if(!s[i].bytes||s[i].bytes==~0u||!s[i].software||!s[i].hardware||(i&&s[i].bytes<=s[i-1].bytes))return G_BAD;for(i=n;i;i--){g_u32 sw=s[i-1].software,margin=sw/8+(sw%8!=0);if(s[i-1].hardware>sw-margin)break;t=s[i-1].bytes;}*out=t;return G_OK;}
int perf_apply(struct p_queue *q,const struct perf_sample *c,g_u32 nc,const struct perf_sample *f,g_u32 nf){g_u32 a,b;int rc=perf_threshold(c,nc,&a);if(rc)return rc;if((rc=perf_threshold(f,nf,&b)))return rc;return p_tune(q,a,b);}
