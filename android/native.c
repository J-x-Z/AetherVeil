// SPDX-License-Identifier: MIT
#include <jni.h>
#include <android/log.h>
#include <time.h>
#ifdef AV_DIAGNOSTIC
#include "../shared/verify.h"
#else
#include "../shared/renderer.h"
#endif
#define API(x) Java_studio_fallenstar_aetherveil_Native_##x
#define JNI(type,fn,...) JNIEXPORT type JNICALL API(fn)(JNIEnv *env,jclass cls,##__VA_ARGS__)
#define AVLOG(...) __android_log_print(ANDROID_LOG_ERROR,"VeilGL",__VA_ARGS__)
JNI(jstring,info,jint k,jint field) {
    if(k<0||k>=AVCount)return NULL;
    const char *v=field==0?AVKey[k]:field==1?AVName[k]:field==2?AVEnglish[k]:field==3?AVHint[k]:AVAccent[k];
    return (*env)->NewStringUTF(env,v);
}
JNI(jint,item,jint group,jint index){return ag_scene((uint32_t)group,index);}
JNI(jint,step,jint style,jint delta){return ag_step(style,delta);}
JNI(jdouble,phase,jint k){return k>=0&&k<AVCount?AVPhase[k]:0;}
JNI(jboolean,sky,jintArray pixels,jint w,jint h,jdouble time,jdouble pulse){
    if(w<1||h<1||w>1024||h>1024||(*env)->GetArrayLength(env,pixels)<w*h)return JNI_FALSE;
    jint *p=(*env)->GetIntArrayElements(env,pixels,NULL);if(!p)return JNI_FALSE;
    int ok=agFill((uint32_t*)p,w,h,time,pulse);
    (*env)->ReleaseIntArrayElements(env,pixels,p,0);return ok?JNI_TRUE:JNI_FALSE;
}
JNI(jlong,open){
    AVGL *gl=calloc(1,sizeof(*gl));
    if(!gl||!avStart(gl)){
        if(gl){AVLOG("GL program: %s",gl->error);avFree(gl);free(gl);}
        return 0;
    }
    return (jlong)(intptr_t)gl;
}
JNI(void,close,jlong p){
    AVGL *g=(AVGL*)(intptr_t)p;if(g){avFree(g);free(g);}
}
JNI(jboolean,frame,jlong p,jint w,jint h,jint k,jdouble time,jfloat yaw,jfloat pitch,jfloat zoom,jboolean dim,jfloat density,jint budget,jdouble hour){
    AVGL *g=(AVGL*)(intptr_t)p;
    if(g)g->chime=k<AVSpatialCount?loom_chime(hour==-2.?avLocalHour():hour):0.f;
    return g&&avDraw(g,0,w,h,k,time,14,yaw,pitch,zoom,dim,density,budget)?JNI_TRUE:JNI_FALSE;
}
JNI(jstring,driver){
    char s[320];snprintf(s,sizeof s,"%s | %s",glGetString(GL_VERSION),glGetString(GL_RENDERER));
    return (*env)->NewStringUTF(env,s);
}
JNI(jintArray,read,jint w,jint h){
    if(w<1||h<1||(double)w*h>6000000.)return NULL;
    jintArray result=(*env)->NewIntArray(env,w*h);if(!result)return NULL;
    uint8_t *buf=malloc((size_t)w*h*4);if(!buf)return NULL;
    glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,buf);
    if(glGetError()!=GL_NO_ERROR){free(buf);return NULL;}
    jint *row=malloc((size_t)w*4);
    if(!row){free(buf);return NULL;}
    for(int y=0;y<h;y++){
        uint8_t *a=buf+(size_t)y*w*4;
        for(int x=0;x<w;x++,a+=4)row[x]=0xff000000u|((uint32_t)a[0]<<16)|((uint32_t)a[1]<<8)|a[2];
        (*env)->SetIntArrayRegion(env,result,(h-y-1)*w,w,row);
    }
    free(row);free(buf);
    return result;
}
#ifdef AV_DIAGNOSTIC
JNI(jstring,verify,jlong p,jint k,jint w,jint h){
    AVGL *g=(AVGL*)(intptr_t)p;
    if(!g||k<0||k>=AVCount||w<32||h<32||(double)w*h>5200000.)return NULL;
    AVTest t;int ok=avCheck(g,w,h,k,.52f,14,&t);
    float l[80],r[80];
    loom_field(AVPhase[k],l);loom_field(AVPhase[k]+2.75,r);
    char s[244];
    snprintf(s,sizeof s,"%s %s range %d-%d MAD %.4f core %.3f hdr=%d q0=%.3f>%.3f",AVKey[k],ok?"ok":"FAIL",t.lo,t.hi,t.delta,t.core,g->hdr,l[0],r[0]);
    return (*env)->NewStringUTF(env,s);
}
JNI(void,finish){glFinish();}
#endif
#include <android/bitmap.h>
JNI(jlong,onset,jdouble now,jboolean motion){
    void *s=ag_open(NULL,now);
    if(s&&ag_notice(s,motion?"AG1:216:1":"AG1:206:1",now)!=1){ag_close(s);s=NULL;}
    return (jlong)(intptr_t)s;
}
JNI(void,dismiss,jlong handle){if(handle)ag_close((void*)(intptr_t)handle);}
JNI(jint,advance,jlong handle,jobject icon,jdouble now,jfloatArray state){
    void *s=(void*)(intptr_t)handle;
    AndroidBitmapInfo desc;uint8_t *ptr=NULL;
    if(!s||AndroidBitmap_getInfo(env,icon,&desc)!=0||desc.width!=desc.height||
       desc.format!=ANDROID_BITMAP_FORMAT_RGBA_8888||desc.stride!=4*desc.width||
       AndroidBitmap_lockPixels(env,icon,(void**)&ptr)!=0)return -1;
    int action=ag_tick(s,ptr,desc.width,now);
    if(action==1)for(size_t i=0;i<desc.height*desc.stride;i+=4){
        uint8_t v=ptr[i];ptr[i]=ptr[i+2];ptr[i+2]=v;
    }
    AndroidBitmap_unlockPixels(env,icon);
    jfloat fade[3]={(float)ag_alpha(s),(float)ag_caption(s),(float)ag_reveal(s)};
    (*env)->SetFloatArrayRegion(env,state,0,3,fade);return action;
}
