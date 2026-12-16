#pragma once
#include "document.h"
typedef struct { const unsigned char *p; unsigned count,stride,width; } Access;
bool accessor(Document *,Json *,unsigned components,Access *);
bool primitive(Document *,Json *,MeshData *,bool fill);
