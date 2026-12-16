#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

enum { S3_MESH=1, S3_RGBA=2, S3_SCENE=3 };
typedef struct {
    uint32_t magic,version,type,bytes,count,extra,reserved,checksum;
} Header;
typedef struct { const void *data; uint32_t bytes; } Block;

static inline uint32_t hash_block(uint32_t hash,Block b) {
    const unsigned char *p=b.data;
    for(uint32_t i=0;i<b.bytes;i++) hash=(hash^p[i])*16777619u;
    return hash;
}
enum { S3_MAGIC=0x42443353, S3_VERSION=1 };
_Static_assert(sizeof(Header)==32,"S3DB v1 header");

const Header *map_binary(const wchar_t *path,unsigned type);
void close_binary(const Header *file);
bool write_binary(const wchar_t *path,unsigned type,unsigned count,unsigned extra,Block a,Block b);
bool valid_binary(const Header *,size_t bytes,unsigned type);
