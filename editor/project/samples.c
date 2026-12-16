#include "project.h"
#include "../../demo/runtime/generated.h"

bool samples(Editor *e,const wchar_t *folder) {
    return sample_project(&e->scene,e->doc,e->exe,folder);
}
