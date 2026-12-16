#include "internal.h"

FILETIME file_stamp(const wchar_t *path) {
    WIN32_FILE_ATTRIBUTE_DATA data;
    if(GetFileAttributesExW(path,GetFileExInfoStandard,&data)) return data.ftLastWriteTime;
    return (FILETIME){0};
}
bool decode_task(TaskData *t,Arena *scratch) {
    const wchar_t *path=t->request.path;
    bool mesh=t->request.type==ASSET_MESH;
    t->request.stamp=file_stamp(path);
    if(*t->request.member) {
        size_t size;
        t->archive=archive_open(path);
        const void *data=archive_extract(t->archive,t->request.member,scratch,&size);
        const wchar_t *suffix=wcsrchr(t->request.member,L'.');
        if(!mesh && suffix && !_wcsicmp(suffix,L".dds")) return data && dds_view(data,size,&t->dds);
        return data && decode_binary(data,size,mesh,&t->decoded);
    }
    const wchar_t *ext=wcsrchr(path,L'.');
    if(!ext) return false;
    if(!mesh && !_wcsicmp(ext,L".dds")) return dds_open(path,&t->dds);
    if(mesh && _wcsicmp(ext,L".s3mesh")) return decode_model(scratch,path,&t->decoded.mesh);
    if(!mesh && _wcsicmp(ext,L".s3tex")) {
        uint32_t *pixels=TAKE(scratch,uint32_t,TEX_SIZE*TEX_SIZE);
        t->decoded.pixels=pixels;
        return pixels && decode_image(path,pixels);
    }
    t->mapped=map_binary(path,mesh?S3_MESH:S3_RGBA);
    return t->mapped && decode_binary(t->mapped,sizeof(Header)+t->mapped->bytes,mesh,&t->decoded);
}
void finish_task(TaskData *t) {
    dds_close(&t->dds);
    archive_close(t->archive);
    close_binary(t->mapped);
    *t=(TaskData){0};
}
