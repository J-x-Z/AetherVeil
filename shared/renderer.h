// SPDX-License-Identifier: MIT
// One register upload per frame. The particle and stroke passes accumulate
// into the same half-float buffer, then five successively wider bloom levels.
#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#if defined(__ANDROID__)
#include <GLES3/gl3.h>
#define AV_PREFIX "#version 300 es\nprecision highp float;\nprecision highp int;\nprecision highp sampler2D;\n"
#elif defined(_WIN32)
#include "../windows/gl33.h"
#define AV_PREFIX "#version 330 core\n"
#else
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl3.h>
#define AV_PREFIX "#version 330 core\n"
#endif
#include "scene_data.h"
#include "chime.h"
#include "engrave.h"
#include "glass.h"
#ifdef __cplusplus
extern "C" {
#endif
extern int32_t desktop_field(double,int32_t,int32_t *,float *,float *);
extern int32_t loom_seal(double,float *);
extern int32_t loom_field(double,float *);
#ifdef __cplusplus
}
#endif
enum { AVParticle,AVPen,AVReduce,AVDevelop,AVClassic,AVPrograms };
typedef struct {
    GLuint programs[AVPrograms],sheets[6],fbos[6],grainTex,vao[2],ubo,stroke;
#ifdef __ANDROID__
    GLint registerLoc[AVPrograms];
#endif
    int w,h,hdr,wires;
    int32_t cursor;
    float cache[32],chime;
    AVStroke *paths;
    char error[1536];
} AVGL;
static GLuint avShader(AVGL *g,GLenum type,const char*source) {
    const char *text[2]={AV_PREFIX,source};
    GLuint name=glCreateShader(type);
    glShaderSource(name,2,text,NULL);glCompileShader(name);
    GLint ok=0;glGetShaderiv(name,GL_COMPILE_STATUS,&ok);
    if(!ok){glGetShaderInfoLog(name,sizeof(g->error)-1,NULL,g->error);glDeleteShader(name);return 0;}
    return name;
}
static int avProgram(AVGL *g,int k,const char *v,const char *f){
    GLuint vertex=avShader(g,GL_VERTEX_SHADER,v);
    if(!vertex)return 0;
    GLuint frag=avShader(g,GL_FRAGMENT_SHADER,f);
    if(!frag){glDeleteShader(vertex);return 0;}
    GLuint p=glCreateProgram();
    glAttachShader(p,vertex);glAttachShader(p,frag);glLinkProgram(p);
    glDeleteShader(vertex);glDeleteShader(frag);
    GLint ok=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);
    if(!ok){glGetProgramInfoLog(p,sizeof(g->error)-1,NULL,g->error);glDeleteProgram(p);return 0;}
    g->programs[k]=p;
#ifdef __ANDROID__
    g->registerLoc[k]=glGetUniformLocation(p,"avsignal[0]");
#endif
    glUseProgram(p);
    for(int i=0;i<6;i++){
        char key[]="t0";key[1]+=(char)i;
        GLint loc=glGetUniformLocation(p,key);
        if(loc>=0)glUniform1i(loc,i);
    }
    return 1;
}
static void avTexture(GLuint name,GLint wrap){
    glBindTexture(GL_TEXTURE_2D,name);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,wrap);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,wrap);
}
static void avFree(AVGL *g){
    glUseProgram(0);glBindVertexArray(0);
    for(int i=0;i<AVPrograms;i++)if(g->programs[i])glDeleteProgram(g->programs[i]);
    glDeleteFramebuffers(6,g->fbos);glDeleteTextures(6,g->sheets);
    glDeleteTextures(1,&g->grainTex);glDeleteVertexArrays(2,g->vao);
    glDeleteBuffers(1,&g->stroke);glDeleteBuffers(1,&g->ubo);
    free(g->paths);memset(g,0,sizeof(*g));
}
static int avStart(AVGL *g){
    memset(g,0,sizeof(*g));g->cursor=-1;g->hdr=1;
    if(!avProgram(g,AVParticle,av_particle,av_point)||
       !avProgram(g,AVPen,av_nib,av_stroke)||
       !avProgram(g,AVReduce,av_screen,av_reduce)||
       !avProgram(g,AVDevelop,av_screen,av_finish)||
       !avProgram(g,AVClassic,av_screen,av_classic))return 0;
    glGenVertexArrays(2,g->vao);
#ifndef __ANDROID__
    glGenBuffers(1,&g->ubo);glBindBuffer(GL_UNIFORM_BUFFER,g->ubo);
    glBufferData(GL_UNIFORM_BUFFER,92*sizeof(float),NULL,GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER,0,g->ubo);
#endif
    glBindVertexArray(g->vao[1]);
    glGenBuffers(1,&g->stroke);glBindBuffer(GL_ARRAY_BUFFER,g->stroke);
    for(int i=0;i<2;i++){
        glVertexAttribPointer(i,4,GL_FLOAT,GL_FALSE,sizeof(AVStroke),(const void*)((uintptr_t)i*16));
        glEnableVertexAttribArray(i);glVertexAttribDivisor(i,1);
    }
    glBindVertexArray(g->vao[0]);
    glGenTextures(6,g->sheets);glGenFramebuffers(6,g->fbos);
    glGenTextures(1,&g->grainTex);glActiveTexture(GL_TEXTURE0);
    avTexture(g->grainTex,GL_REPEAT);
    glTexImage2D(GL_TEXTURE_2D,0,GL_R8,128,128,0,GL_RED,GL_UNSIGNED_BYTE,grain);
    glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_DITHER);
#ifndef __ANDROID__
    glEnable(GL_PROGRAM_POINT_SIZE);
#endif
    return glGetError()==GL_NO_ERROR;
}
static void avUse(AVGL *g,int slot,const float *data){
    glUseProgram(g->programs[slot]);
#ifdef __ANDROID__
    if(g->registerLoc[slot]>=0)glUniform4fv(g->registerLoc[slot],23,data);
#else
    (void)data;
#endif
}
static int avSize(AVGL *g,int w,int h){
    if(g->w==w&&g->h==h)return 1;
    glActiveTexture(GL_TEXTURE0);
    for(int i=0;i<6;i++){
        avTexture(g->sheets[i],GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D,0,g->hdr?GL_RGBA16F:GL_RGBA8,w>>i,h>>i,0,GL_RGBA,g->hdr?GL_HALF_FLOAT:GL_UNSIGNED_BYTE,NULL);
        glBindFramebuffer(GL_FRAMEBUFFER,g->fbos[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,g->sheets[i],0);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){
            if(g->hdr){g->hdr=0;return avSize(g,w,h);}
            return 0;
        }
    }
    g->w=w;g->h=h;
    return 1;
}
// Size limits apply to the HDR pyramid, never to a cropped part of the scene.
// A folded screen can therefore reflow without any inherited pan or canvas.
static int avDraw(AVGL *g,GLuint dest,int width,int height,int k,double seconds,int wires,
                  float yaw,float pitch,float zoom,int dim,float density,int budget){
    if(k<0||k>=AVCount||!isfinite(seconds)||seconds<0.||!(density>=.12f&&density<=2.f)||
       !(zoom>=.3f&&zoom<=3.f)||width<32||height<32||wires<4||wires>14)return 0;
    int w=width,h=height;
    if(budget>0&&width*(double)height>budget){
        double ratio=sqrt(budget/((double)width*height));
        w=(int)fmax(32.,floor(.5+width*ratio));h=(int)fmax(32.,floor(.5+height*ratio));
    }
    float u[92]={0};
    if(k<AVLumenCount){
        double phase=fmod(seconds,120.);
        if((k<AVSpatialCount?loom_field(phase,u):loom_seal(phase,u))!=0)return 0;
        float mass=0;
        for(int i=32;i<64;i++)mass+=u[i];
        if(!(fabsf(mass-1.f)<1e-5f))return 0;
        if(!avSize(g,w,h))return 0;
    }else{
        if(wires!=g->wires){g->cursor=-1;g->wires=wires;}
        if(desktop_field(fmod(seconds,2048.),wires,&g->cursor,g->cache,u)<0)return 0;
    }
    u[80]=(float)w;u[81]=(float)h;u[82]=(float)k;u[83]=dim?1.f:0.f;
    u[84]=yaw;u[85]=pitch;u[86]=k<AVSpatialCount?zoom:1.f;u[87]=(float)AVLight[k];
    u[88]=1.f/density;u[89]=density;u[90]=(float)AVFit[k];u[91]=k<AVSpatialCount?g->chime:0.f;
#ifndef __ANDROID__
    glBindBuffer(GL_UNIFORM_BUFFER,g->ubo);
    glBufferSubData(GL_UNIFORM_BUFFER,0,sizeof(u),u);
#endif
    glActiveTexture(GL_TEXTURE0);glBindVertexArray(g->vao[0]);
    if(k>=AVLumenCount){
        glBindFramebuffer(GL_FRAMEBUFFER,dest);glViewport(0,0,width,height);
        avUse(g,AVClassic,u);glBindTexture(GL_TEXTURE_2D,g->grainTex);
        glDrawArrays(GL_TRIANGLES,0,3);
        return glGetError()==GL_NO_ERROR;
    }
    glBindFramebuffer(GL_FRAMEBUFFER,g->fbos[0]);glViewport(0,0,w,h);
    glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);
    avUse(g,AVParticle,u);
    glDrawArrays(GL_POINTS,0,(GLsizei)lround(AVPoints[k]*density));
    if(k>=AVSpatialCount){
        if(!g->paths)g->paths=(AVStroke*)calloc(AVCAP,sizeof(AVStroke));
        if(!g->paths)return 0;
        int n=engrave(g->paths,k,(float)w,(float)h,u);
        if(n<=0||n>=AVCAP)return 0;
        avUse(g,AVPen,u);
        glBindVertexArray(g->vao[1]);glBindBuffer(GL_ARRAY_BUFFER,g->stroke);
        glBufferData(GL_ARRAY_BUFFER,n*sizeof(AVStroke),g->paths,GL_STREAM_DRAW);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,n);
        glBindVertexArray(g->vao[0]);
    }
    glDisable(GL_BLEND);
    avUse(g,AVReduce,u);
    for(int i=1;i<6;i++){
        glBindFramebuffer(GL_FRAMEBUFFER,g->fbos[i]);glViewport(0,0,w>>i,h>>i);
        glBindTexture(GL_TEXTURE_2D,g->sheets[i-1]);glDrawArrays(GL_TRIANGLES,0,3);
    }
    glBindFramebuffer(GL_FRAMEBUFFER,dest);glViewport(0,0,width,height);
    avUse(g,AVDevelop,u);
    for(int i=0;i<6;i++){
        glActiveTexture(GL_TEXTURE0+i);glBindTexture(GL_TEXTURE_2D,g->sheets[i]);
    }
    glDrawArrays(GL_TRIANGLES,0,3);
    return glGetError()==GL_NO_ERROR;
}
