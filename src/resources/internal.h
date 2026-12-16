#pragma once
#include "../dx11/internal.h"
#include "../assets/decode.h"
#include "../io/container.h"
#include <wchar.h>
#include "../assets/dds.h"

typedef struct {
    wchar_t path[MAX_PATH],member[124];
    unsigned refs,generation,slot,revision;
    AssetType type;
    FILETIME stamp;
    bool pending,failed;
    size_t bytes;
    uint64_t age;
} Asset;
typedef struct {
    Asset request;
    Resource handle;
    Decoded decoded;
    Dds dds;
    const Archive *archive;
    const Header *mapped;
    bool success;
} TaskData;
struct Resources {
    Renderer *renderer;
    Arena table,scratch;
    Asset *entries;
    unsigned capacity,cursor;
    size_t budget,resident,ceiling;
    ULONGLONG next_poll;
    uint64_t clock;
    HANDLE wake,done,worker;
    volatile LONG stop;
    bool busy,streaming;
    TaskData task;
};
Asset *lookup(Resources *,Resource);
FILETIME file_stamp(const wchar_t *path);
bool decode_task(TaskData *,Arena *);
void finish_task(TaskData *);
bool make_room(Resources *,size_t);
void evict(Resources *,Asset *);

void budget_refresh(Resources *);
void budget_apply(Resources *,VideoMemory);
