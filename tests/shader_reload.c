#include "../src/dx11/internal.h"
#undef NDEBUG
#include <assert.h>

static FILETIME stamp(void) {
    WIN32_FILE_ATTRIBUTE_DATA info;
    assert(GetFileAttributesExW(L"out\\shader-test\\tonePS.s3c",GetFileExInfoStandard,&info));
    return info.ftLastWriteTime;
}
int main(void) {
    Arena a;
    assert(arena_init(&a,3*1024*1024));
    Renderer *r=renderer_create(&a,NULL,32,32);
    assert(r);
    FILETIME before=stamp();
    r->shader_hash=0;
    assert(renderer_reload_shaders(r));
    FILETIME after=stamp();
    assert(!CompareFileTime(&before,&after));
    unsigned old=r->shader_hash;
    ID3D11PixelShader *tone=r->post.tone;
    const char *path="out/shader-test/post.hlsli";
    FILE *f=fopen(path,"ab");
    assert(f && fputs("\n#error intentional_reload_test\n",f)>=0 && !fclose(f));
    assert(!renderer_reload_shaders(r) && old==r->shader_hash && tone==r->post.tone);
    assert(CopyFileW(L"shaders\\post.hlsli",L"out\\shader-test\\post.hlsli",FALSE));
    f=fopen(path,"ab");
    assert(f && fputs("\n// reload\n",f)>=0 && !fclose(f));
    assert(renderer_reload_shaders(r) && old!=r->shader_hash);
    renderer_destroy(r);
    arena_free(&a);
    puts("Shader cache, invalid source rollback and reload OK");
    return 0;
}
