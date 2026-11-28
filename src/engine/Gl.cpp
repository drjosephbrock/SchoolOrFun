#include "engine/Gl.h"
#include <SDL3/SDL.h>

#define SCHOOL_GL_DEFINE(type, name) type school_##name = nullptr;
SCHOOL_GL_FUNCS(SCHOOL_GL_DEFINE)
#undef SCHOOL_GL_DEFINE

bool loadGlFunctions() {
    bool ok = true;
#define SCHOOL_GL_LOAD(type, name)                                              \
    school_##name = reinterpret_cast<type>(SDL_GL_GetProcAddress(#name));       \
    if (!school_##name) { SDL_Log("Missing GL function: %s", #name); ok = false; }
    SCHOOL_GL_FUNCS(SCHOOL_GL_LOAD)
#undef SCHOOL_GL_LOAD
    return ok;
}
