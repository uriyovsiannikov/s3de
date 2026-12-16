#include "s3de/frustum.h"
#include "s3de/camera.h"
#undef NDEBUG
#include <assert.h>

void test_math(void) {
    assert(!in_frustum((Vec3){0,0,-2},1,1));
    assert(in_frustum((Vec3){3,0,2},1,1));
    assert(!in_frustum((Vec3){4,0,2},1,1));
    Camera c={{3,2,1},1.57079633f,.4f};
    Vec3 front=rotate3(orientation(c),(Vec3){0,0,1});
    assert(front.y>0 && front.x>.9f);
    Mat4 view=view_matrix(c);
    Vec3 p=transform_point(&view,vadd(c.position,front));
    assert(fabsf(p.x)+fabsf(p.y)+fabsf(p.z-1)<.00001f);
    assert(unit3((Vec3){0}).x==0);
}
