// SPDX-License-Identifier: MIT
// Compile the same desktop GLSL away from the desktop, in a private FBO.
#include "../shared/renderer.h"
#include <OpenGL/OpenGL.h>
int main(void){
    CGLContextObj ctx; CGLPixelFormatObj pf; GLint n;
    CGLPixelFormatAttribute flags[]={kCGLPFAOpenGLProfile,(CGLPixelFormatAttribute)0x4100,kCGLPFAAccelerated,0};
    if(CGLChoosePixelFormat(flags,&pf,&n)||!n||CGLCreateContext(pf,0,&ctx))return 2;
    CGLReleasePixelFormat(pf);CGLSetCurrentContext(ctx);
    printf("%s %s\n",glGetString(GL_VERSION),glGetString(GL_RENDERER));
    AVGL g;
    if(!avStart(&g)){fprintf(stderr,"%s\n",g.error);return 3;}
    GLuint out,t;glGenFramebuffers(1,&out);glBindFramebuffer(GL_FRAMEBUFFER,out);
    glGenTextures(1,&t);avTexture(t,GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,640,360,0,GL_RGBA,GL_UNSIGNED_BYTE,0);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t,0);
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)return 4;
    static unsigned char px[640*360*4];
    for(int k=0;k<AVCount;k++){
        if(!avDraw(&g,out,640,360,k,AVPhase[k],14,0,0,1,0,.75f,0)){fprintf(stderr,"draw %d\n",k);return 5;}
        glReadPixels(0,0,640,360,GL_RGBA,GL_UNSIGNED_BYTE,px);
        int mx=0,mn=765;
        for(int i=0;i<640*360*4;i+=4){int c=px[i]+px[i+1]+px[i+2];if(c>mx)mx=c;if(c<mn)mn=c;}
        printf("%s %d-%d\n",AVKey[k],mn,mx);
        if(mx-mn<8)return 6;
    }
    avFree(&g);glDeleteFramebuffers(1,&out);glDeleteTextures(1,&t);
    CGLSetCurrentContext(NULL);CGLReleaseContext(ctx);return 0;
}
