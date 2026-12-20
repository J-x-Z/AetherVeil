// SPDX-License-Identifier: MIT
// Load only the GL 3.3 calls we use. Builds with the Windows SDK alone.
#pragma once
#include <windows.h>
#include <GL/gl.h>
#include <stddef.h>
#include <stdint.h>
#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_UNIFORM_BUFFER 0x8A11
#define GL_ARRAY_BUFFER 0x8892
#define GL_STREAM_DRAW 0x88E0
#define GL_DYNAMIC_DRAW 0x88E8
#define GL_FRAMEBUFFER 0x8D40
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_RGBA16F 0x881A
#define GL_R8 0x8229
#define GL_HALF_FLOAT 0x140B
#define GL_CLAMP_TO_EDGE 0x812F
#define GL_PROGRAM_POINT_SIZE 0x8642
#define GL_TEXTURE0 0x84C0
#define AV_GL_FUNCTIONS(X) \
 X(GLuint,glCreateShader,GLenum) \
 X(void,glShaderSource,GLuint,GLsizei,const char*const*,const GLint*) \
 X(void,glCompileShader,GLuint) \
 X(void,glGetShaderiv,GLuint,GLenum,GLint*) \
 X(void,glGetShaderInfoLog,GLuint,GLsizei,GLsizei*,char*) \
 X(void,glDeleteShader,GLuint) \
 X(GLuint,glCreateProgram,void) \
 X(void,glAttachShader,GLuint,GLuint) \
 X(void,glLinkProgram,GLuint) \
 X(void,glGetProgramiv,GLuint,GLenum,GLint*) \
 X(void,glGetProgramInfoLog,GLuint,GLsizei,GLsizei*,char*) \
 X(void,glDeleteProgram,GLuint) \
 X(void,glUseProgram,GLuint) \
 X(GLint,glGetUniformLocation,GLuint,const char*) \
 X(void,glUniform1i,GLint,GLint) \
 X(void,glGenBuffers,GLsizei,GLuint*) \
 X(void,glBindBuffer,GLenum,GLuint) \
 X(void,glBindBufferBase,GLenum,GLuint,GLuint) \
 X(void,glBufferData,GLenum,ptrdiff_t,const void*,GLenum) \
 X(void,glBufferSubData,GLenum,ptrdiff_t,ptrdiff_t,const void*) \
 X(void,glDeleteBuffers,GLsizei,const GLuint*) \
 X(void,glGenVertexArrays,GLsizei,GLuint*) \
 X(void,glBindVertexArray,GLuint) \
 X(void,glDeleteVertexArrays,GLsizei,const GLuint*) \
 X(void,glEnableVertexAttribArray,GLuint) \
 X(void,glVertexAttribPointer,GLuint,GLint,GLenum,GLboolean,GLsizei,const void*) \
 X(void,glVertexAttribDivisor,GLuint,GLuint) \
 X(void,glDrawArraysInstanced,GLenum,GLint,GLsizei,GLsizei) \
 X(void,glGenFramebuffers,GLsizei,GLuint*) \
 X(void,glBindFramebuffer,GLenum,GLuint) \
 X(void,glFramebufferTexture2D,GLenum,GLenum,GLenum,GLuint,GLint) \
 X(GLenum,glCheckFramebufferStatus,GLenum) \
 X(void,glDeleteFramebuffers,GLsizei,const GLuint*) \
 X(void,glActiveTexture,GLenum)
#define AV_GL_DECLARE(r,n,...) static r(APIENTRY *n)(__VA_ARGS__)=nullptr;
AV_GL_FUNCTIONS(AV_GL_DECLARE)
static bool avLoadGL(){
#define AV_GL_LOAD(r,n,...) n=reinterpret_cast<decltype(n)>(wglGetProcAddress(#n)); if((uintptr_t)n<=3||(intptr_t)n==-1)return false;
    AV_GL_FUNCTIONS(AV_GL_LOAD)
    return true;
}
