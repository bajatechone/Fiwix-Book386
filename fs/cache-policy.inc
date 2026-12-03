/* Soft budget: 50% of usable RAM in buffer data. It does not cap allocations
 * when no buffer of the requested size can be reused. Units: KiB and pages. */
static int perf_cache_should_grow(unsigned int free_pages, unsigned int min,
                                  unsigned int buffer_kb, unsigned int total_pages,
                                  int reusable)
{
    if(!reusable) return free_pages>=2;
    return free_pages>min && buffer_kb<total_pages*2U;
}
