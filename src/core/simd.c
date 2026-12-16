#include "s3de/simd.h"
#include <immintrin.h>
#include <cpuid.h>
#include <stdatomic.h>

SimdPath simd_path(void) {
    static atomic_int cached;
    int mode=atomic_load_explicit(&cached,memory_order_relaxed);
    if(!mode) {
        unsigned a,b,c,d;
        mode=1;
        if(__get_cpuid(1,&a,&b,&c,&d) && (c&bit_OSXSAVE) && (c&bit_AVX)) {
            __asm__("xgetbv":"=a"(a),"=d"(d):"c"(0));
            if((a&6)==6 && __get_cpuid_count(7,0,&a,&b,&c,&d) && (b&bit_AVX2)) mode=2;
        }
        atomic_store_explicit(&cached,mode,memory_order_relaxed);
    }
    return mode==2?S3_AVX2:S3_SSE2;
}
static bool sse(const unsigned *a,const unsigned *b,size_t n) {
    for(;n>=4;n-=4,a+=4,b+=4) {
        __m128i x=_mm_loadu_si128((const __m128i*)a);
        __m128i y=_mm_loadu_si128((const __m128i*)b);
        if(_mm_movemask_epi8(_mm_cmpeq_epi32(x,y))!=65535) return false;
    }
    for(size_t i=0;i<n;i++) if(a[i]!=b[i]) return false;
    return true;
}
__attribute__((target("avx2")))
static bool avx(const unsigned *a,const unsigned *b,size_t n) {
    for(;n>=8;n-=8,a+=8,b+=8) {
        __m256i x=_mm256_loadu_si256((const __m256i*)a);
        __m256i y=_mm256_loadu_si256((const __m256i*)b);
        if(_mm256_movemask_epi8(_mm256_cmpeq_epi32(x,y))!=-1) return false;
    }
    return sse(a,b,n);
}
bool signatures_equal(const unsigned *a,const unsigned *b,size_t n,SimdPath mode) {
    return mode==S3_AVX2 && simd_path()==S3_AVX2?avx(a,b,n):sse(a,b,n);
}
