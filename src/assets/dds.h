#pragma once
#include "s3de/material.h"
typedef struct {
    const void *base,*pixels;
    unsigned width,height,pitch,format;
    struct { const void *pixels; unsigned width,height,pitch; } levels[15];
    unsigned count;
} Dds;
bool dds_view(const void *,size_t,Dds *);
bool dds_open(const wchar_t *,Dds *);
void dds_close(Dds *);
unsigned dds_upload(Renderer *,const Dds *,unsigned slot);
