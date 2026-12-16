#pragma once
enum { HIZ_LEVELS=14 };
typedef struct {
    ID3D11ShaderResourceView *all,*level[HIZ_LEVELS];
    ID3D11UnorderedAccessView *write[HIZ_LEVELS];
    unsigned width,height,count;
} Pyramid;
bool hiz_resize(Renderer *,unsigned,unsigned);
void hiz_free(Pyramid *);
void hiz_build(Renderer *);
