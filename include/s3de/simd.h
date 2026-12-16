#pragma once
#include <stdbool.h>
#include <stddef.h>

typedef enum { S3_SSE2, S3_AVX2 } SimdPath;
SimdPath simd_path(void);
bool signatures_equal(const unsigned *a,const unsigned *b,size_t n,SimdPath mode);

typedef struct { float lo[3][8],hi[3][8]; } Bounds8;
typedef struct { float component[3][8]; } Vectors8;
// Expand each lane by its linear motion and test it against one AABB.
unsigned swept_mask8(const Bounds8 *,const Vectors8 *velocity,float dt,
                     const float lo[3],const float hi[3],SimdPath);
