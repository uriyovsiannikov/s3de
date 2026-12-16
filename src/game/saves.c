#include "s3de/saves.h"
#include "../io/container.h"
#include <string.h>

enum { GAME_SAVE=6 };
bool save_write(const wchar_t *path,unsigned version,const void *data,unsigned bytes) {
    return data && bytes && write_binary(path,GAME_SAVE,1,version,(Block){data,bytes},(Block){0});
}
bool save_read(const wchar_t *path,unsigned version,void *data,unsigned bytes) {
    const Header *file=map_binary(path,GAME_SAVE);
    if(!file) return false;
    bool ok=data && bytes && file->count==1 && file->extra==version && file->bytes==bytes;
    if(ok) memcpy(data,file+1,bytes);
    close_binary(file);
    return ok;
}
