#include "s3de/simd.h"
#include <immintrin.h>

__attribute__((target("avx2")))
static unsigned overlap_avx(const Bounds8 *b,const Vectors8 *v,float dt,
                            const float lo[3],const float hi[3]) {
    __m256 mask=_mm256_castsi256_ps(_mm256_set1_epi32(-1));
    for(unsigned a=0;a<3;a++) {
        __m256 d=_mm256_mul_ps(_mm256_loadu_ps(v->component[a]),_mm256_set1_ps(dt));
        __m256 min=_mm256_add_ps(_mm256_loadu_ps(b->lo[a]),_mm256_min_ps(d,_mm256_setzero_ps()));
        __m256 max=_mm256_add_ps(_mm256_loadu_ps(b->hi[a]),_mm256_max_ps(d,_mm256_setzero_ps()));
        mask=_mm256_and_ps(mask,_mm256_cmp_ps(min,_mm256_set1_ps(hi[a]),_CMP_LE_OQ));
        mask=_mm256_and_ps(mask,_mm256_cmp_ps(max,_mm256_set1_ps(lo[a]),_CMP_GE_OQ));
    }
    return _mm256_movemask_ps(mask);
}
unsigned swept_mask8(const Bounds8 *b,const Vectors8 *v,float dt,
                     const float lo[3],const float hi[3],SimdPath mode) {
    if(mode==S3_AVX2 && simd_path()==S3_AVX2) return overlap_avx(b,v,dt,lo,hi);
    unsigned mask=255;
    for(unsigned a=0;a<3;a++) for(unsigned i=0;i<8;i++) {
        float d=v->component[a][i]*dt;
        if(b->lo[a][i]+(d<0?d:0)>hi[a] || b->hi[a][i]+(d>0?d:0)<lo[a]) mask&=~(1u<<i);
    }
    return mask;
}
