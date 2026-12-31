// The handful of OpenGL 3.3 functions Vigil uses
#pragma once
#include <windows.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <GL/wglext.h>
#define GLF(X) X(PFNGLCREATESHADERPROC,glCreateShader) X(PFNGLSHADERSOURCEPROC,glShaderSource) X(PFNGLCOMPILESHADERPROC,glCompileShader) X(PFNGLGETSHADERIVPROC,glGetShaderiv) \
 X(PFNGLGETSHADERINFOLOGPROC,glGetShaderInfoLog) X(PFNGLCREATEPROGRAMPROC,glCreateProgram) X(PFNGLATTACHSHADERPROC,glAttachShader) X(PFNGLLINKPROGRAMPROC,glLinkProgram) \
 X(PFNGLGETPROGRAMIVPROC,glGetProgramiv) X(PFNGLGETPROGRAMINFOLOGPROC,glGetProgramInfoLog) X(PFNGLUSEPROGRAMPROC,glUseProgram) X(PFNGLGETUNIFORMLOCATIONPROC,glGetUniformLocation) \
 X(PFNGLUNIFORM1FPROC,glUniform1f) X(PFNGLUNIFORM2FPROC,glUniform2f) X(PFNGLUNIFORM3FPROC,glUniform3f) X(PFNGLUNIFORM1IPROC,glUniform1i) X(PFNGLUNIFORM4IPROC,glUniform4i) X(PFNGLUNIFORM4FPROC,glUniform4f) X(PFNGLUNIFORM4FVPROC,glUniform4fv) \
 X(PFNGLGENVERTEXARRAYSPROC,glGenVertexArrays) X(PFNGLBINDVERTEXARRAYPROC,glBindVertexArray) X(PFNGLGENFRAMEBUFFERSPROC,glGenFramebuffers) X(PFNGLBINDFRAMEBUFFERPROC,glBindFramebuffer) \
 X(PFNGLFRAMEBUFFERTEXTURE2DPROC,glFramebufferTexture2D) X(PFNGLDELETEFRAMEBUFFERSPROC,glDeleteFramebuffers) X(PFNGLACTIVETEXTUREPROC,glActiveTexture) \
 X(PFNGLGENQUERIESPROC,glGenQueries) X(PFNGLDELETEQUERIESPROC,glDeleteQueries) X(PFNGLBEGINQUERYPROC,glBeginQuery) X(PFNGLENDQUERYPROC,glEndQuery) X(PFNGLGETQUERYOBJECTIVPROC,glGetQueryObjectiv) X(PFNGLGETQUERYOBJECTUI64VPROC,glGetQueryObjectui64v) \
 X(PFNGLBLITFRAMEBUFFERPROC,glBlitFramebuffer) X(PFNGLDELETEPROGRAMPROC,glDeleteProgram) X(PFNGLDELETESHADERPROC,glDeleteShader)
#define X(t,n) inline t n = nullptr;
GLF(X)
#undef X
inline bool loadGL() {
    bool ok = true;
#define X(t,n) n = (t)(void*)wglGetProcAddress(#n); ok = ok && n;
    GLF(X)
#undef X
    return ok;
}
