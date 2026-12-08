#include "GLApi.h"

#define GLAPI_DEFINE(ret, name, ...) PFN_gl##name gl##name = nullptr;
GLAPI_FUNCTIONS(GLAPI_DEFINE)
#undef GLAPI_DEFINE

bool glapi::load(LoadProc loader, std::string& missing)
{
    missing.clear();
#define GLAPI_LOAD(ret, name, ...)                                         \
    gl##name = reinterpret_cast<PFN_gl##name>(loader("gl" #name));         \
    if (!gl##name) missing += " gl" #name;
    GLAPI_FUNCTIONS(GLAPI_LOAD)
#undef GLAPI_LOAD
    return missing.empty();
}
