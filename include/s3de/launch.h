#pragma once
#include "project.h"
enum { LAUNCH_VERSION=0x53334c01 };
typedef struct {
    wchar_t title[48],company[48],version[24];
    unsigned scenes[MAPS];
    unsigned console,hot_reload;
} Launch;
