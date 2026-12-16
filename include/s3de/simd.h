#pragma once
#include <stdbool.h>
#include <stddef.h>

typedef enum { S3_SSE2, S3_AVX2 } SimdPath;
SimdPath simd_path(void);
bool signatures_equal(const unsigned *a,const unsigned *b,size_t n,SimdPath mode);
