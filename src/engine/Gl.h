#pragma once
// Minimal OpenGL 3.3 function loader. Only the renderer should include this.
#include <SDL3/SDL_opengl.h>

#define SCHOOL_GL_FUNCS(X)                                         \
    X(PFNGLCREATESHADERPROC, glCreateShader)                       \
    X(PFNGLSHADERSOURCEPROC, glShaderSource)                       \
    X(PFNGLCOMPILESHADERPROC, glCompileShader)                     \
    X(PFNGLGETSHADERIVPROC, glGetShaderiv)                         \
    X(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog)               \
    X(PFNGLDELETESHADERPROC, glDeleteShader)                       \
    X(PFNGLCREATEPROGRAMPROC, glCreateProgram)                     \
    X(PFNGLATTACHSHADERPROC, glAttachShader)                       \
    X(PFNGLLINKPROGRAMPROC, glLinkProgram)                         \
    X(PFNGLGETPROGRAMIVPROC, glGetProgramiv)                       \
    X(PFNGLGETPROGRAMINFOLOGPROC, glGetProgramInfoLog)             \
    X(PFNGLUSEPROGRAMPROC, glUseProgram)                           \
    X(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation)           \
    X(PFNGLUNIFORMMATRIX4FVPROC, glUniformMatrix4fv)               \
    X(PFNGLUNIFORM1IPROC, glUniform1i)                             \
    X(PFNGLUNIFORM2FPROC, glUniform2f)                             \
    X(PFNGLUNIFORM4FPROC, glUniform4f)                             \
    X(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays)                 \
    X(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray)                 \
    X(PFNGLGENBUFFERSPROC, glGenBuffers)                           \
    X(PFNGLBINDBUFFERPROC, glBindBuffer)                           \
    X(PFNGLBUFFERDATAPROC, glBufferData)                           \
    X(PFNGLBUFFERSUBDATAPROC, glBufferSubData)                     \
    X(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer)         \
    X(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray) \
    X(PFNGLACTIVETEXTUREPROC, glActiveTexture)                     \
    X(PFNGLGENERATEMIPMAPPROC, glGenerateMipmap)                   \
    X(PFNGLGENFRAMEBUFFERSPROC, glGenFramebuffers)                 \
    X(PFNGLDELETEFRAMEBUFFERSPROC, glDeleteFramebuffers)           \
    X(PFNGLBINDFRAMEBUFFERPROC, glBindFramebuffer)                 \
    X(PFNGLFRAMEBUFFERTEXTURE2DPROC, glFramebufferTexture2D)       \
    X(PFNGLCHECKFRAMEBUFFERSTATUSPROC, glCheckFramebufferStatus)   \
    X(PFNGLBLENDFUNCSEPARATEPROC, glBlendFuncSeparate)

#define SCHOOL_GL_DECLARE(type, name) extern type school_##name;
SCHOOL_GL_FUNCS(SCHOOL_GL_DECLARE)
#undef SCHOOL_GL_DECLARE

// Route calls to our loaded pointers (some names are also declared by system GL headers).
#define glCreateShader school_glCreateShader
#define glShaderSource school_glShaderSource
#define glCompileShader school_glCompileShader
#define glGetShaderiv school_glGetShaderiv
#define glGetShaderInfoLog school_glGetShaderInfoLog
#define glDeleteShader school_glDeleteShader
#define glCreateProgram school_glCreateProgram
#define glAttachShader school_glAttachShader
#define glLinkProgram school_glLinkProgram
#define glGetProgramiv school_glGetProgramiv
#define glGetProgramInfoLog school_glGetProgramInfoLog
#define glUseProgram school_glUseProgram
#define glGetUniformLocation school_glGetUniformLocation
#define glUniformMatrix4fv school_glUniformMatrix4fv
#define glUniform1i school_glUniform1i
#define glUniform2f school_glUniform2f
#define glUniform4f school_glUniform4f
#define glGenVertexArrays school_glGenVertexArrays
#define glBindVertexArray school_glBindVertexArray
#define glGenBuffers school_glGenBuffers
#define glBindBuffer school_glBindBuffer
#define glBufferData school_glBufferData
#define glBufferSubData school_glBufferSubData
#define glVertexAttribPointer school_glVertexAttribPointer
#define glEnableVertexAttribArray school_glEnableVertexAttribArray
#define glActiveTexture school_glActiveTexture
#define glGenerateMipmap school_glGenerateMipmap
#define glGenFramebuffers school_glGenFramebuffers
#define glDeleteFramebuffers school_glDeleteFramebuffers
#define glBindFramebuffer school_glBindFramebuffer
#define glFramebufferTexture2D school_glFramebufferTexture2D
#define glCheckFramebufferStatus school_glCheckFramebufferStatus
#define glBlendFuncSeparate school_glBlendFuncSeparate

// Returns false if any function failed to load.
bool loadGlFunctions();
