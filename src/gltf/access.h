#pragma once
#include "document.h"
typedef struct { const unsigned char *p; unsigned count,stride,width; } Access;
enum { JOINT_IDS=5, WEIGHTS=6, KEY_TIME=7 };
bool accessor(Document *,Json *,unsigned components,Access *);
bool primitive(Document *,Json *,MeshData *,bool fill,unsigned *source_ids);
