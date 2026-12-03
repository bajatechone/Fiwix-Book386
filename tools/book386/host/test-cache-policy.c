#include <assert.h>
#include "../cache-policy.inc"
int main(void) {
    assert(perf_cache_should_grow(200,170,6000,3437,1));
    assert(!perf_cache_should_grow(200,170,6874,3437,1));
    assert(!perf_cache_should_grow(170,170,6000,3437,1));
    assert(perf_cache_should_grow(2,170,10000,3437,0));
    assert(!perf_cache_should_grow(1,170,10000,3437,0));
    return 0;
}
