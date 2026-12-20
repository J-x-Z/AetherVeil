// SPDX-License-Identifier: MIT
package studio.fallenstar.aetherveil;
import android.opengl.*;
import android.view.Surface;
import static android.opengl.EGL14.*;

/** A context belongs to one render thread. Window and pbuffer tests share
 * the entire GPU pipeline and Aether register. */
final class Device implements AutoCloseable {
    EGLDisplay display=EGL_NO_DISPLAY;
    EGLSurface surface=EGL_NO_SURFACE;
    EGLContext context=EGL_NO_CONTEXT;
    EGLConfig config;
    long gpu;
    final int[] value=new int[1];
    int width,height;
    static void require(boolean ok,String step){
        if(!ok)throw new IllegalStateException(step+" (EGL 0x"+Integer.toHexString(eglGetError())+")");
    }
    void create(boolean pbuffer){
        display=eglGetDisplay(EGL_DEFAULT_DISPLAY);
        require(display!=EGL_NO_DISPLAY&&eglInitialize(display,null,0,null,0),"display");
        int[] attrs={EGL_RENDERABLE_TYPE,0x40,EGL_SURFACE_TYPE,pbuffer?EGL_PBUFFER_BIT:EGL_WINDOW_BIT,
                     EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,
                     EGL_DEPTH_SIZE,0,EGL_STENCIL_SIZE,0,EGL_NONE};
        EGLConfig[] configs=new EGLConfig[1];
        require(eglChooseConfig(display,attrs,0,configs,0,1,value,0)&&value[0]>0,"GLES 3");
        config=configs[0];
        context=eglCreateContext(display,config,EGL_NO_CONTEXT,new int[]{EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE},0);
        require(context!=null&&context!=EGL_NO_CONTEXT,"context");
    }
    void bind(Surface window,int w,int h){
        if(context==EGL_NO_CONTEXT)create(window==null);
        if(surface!=EGL_NO_SURFACE)unbind();
        surface=window==null?eglCreatePbufferSurface(display,config,new int[]{EGL_WIDTH,w,EGL_HEIGHT,h,EGL_NONE},0)
                            :eglCreateWindowSurface(display,config,window,new int[]{EGL_NONE},0);
        require(surface!=null&&surface!=EGL_NO_SURFACE,"surface");
        require(eglMakeCurrent(display,surface,surface,context),"bind");
        measure();
        if(gpu==0){gpu=Native.open();require(gpu!=0,"Aether Veil GL");}
    }
    void measure(){
        require(eglQuerySurface(display,surface,EGL_WIDTH,value,0),"width");width=value[0];
        require(eglQuerySurface(display,surface,EGL_HEIGHT,value,0),"height");height=value[0];
    }
    void draw(Field f,float amount,int budget,double local){
        require(Native.frame(gpu,width,height,f.style,f.phase(),f.yaw,f.pitch,f.zoom,f.dim,amount,budget,local),"draw");
    }
    void present(){require(eglSwapBuffers(display,surface),"present");}
    void unbind(){
        eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
        if(surface!=null&&surface!=EGL_NO_SURFACE)eglDestroySurface(display,surface);
        surface=EGL_NO_SURFACE;
    }
    public void close(){
        if(display==null||display==EGL_NO_DISPLAY)return;
        if(gpu!=0){Native.close(gpu);gpu=0;}
        unbind();
        if(context!=null&&context!=EGL_NO_CONTEXT)eglDestroyContext(display,context);
        context=EGL_NO_CONTEXT;eglTerminate(display);display=EGL_NO_DISPLAY;eglReleaseThread();
    }
}
