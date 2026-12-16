#pragma once
#include "build.h"

enum { TITLE_FIELD=101, COMPANY_FIELD, VERSION_FIELD, ICON_FIELD, ICON_BROWSE,
       PROFILE_FIELD, START_FIELD, LEVELS_FIELD, LOG_FIELD, RELOAD_FIELD, BUILD_NOW, BUILD_RUN };
bool build_controls(HWND,Editor *,const Profile *);
