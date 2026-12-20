// SPDX-License-Identifier: MIT
// Drive a private, app-owned virtual screen. Never mirror the user's screen.
package studio.fallenstar.aetherveil;
import android.app.*;
import android.view.*;
import android.content.*;
import android.os.*;
import android.hardware.display.*;
import android.graphics.*;
import android.media.*;
import java.util.concurrent.*;
import java.util.concurrent.atomic.*;

final class LivePanel implements TextureView.SurfaceTextureListener,Glass.Target {
    final Check check;
    final AtomicInteger frames=new AtomicInteger();
    volatile Throwable problem;
    Presentation host;
    TextureView view;
    Glass panel;
    Loop loop;
    LivePanel(Check owner){check=owner;}
    public void onSurfaceTextureAvailable(SurfaceTexture t,int w,int h){loop.attach(new Surface(t),t);loop.visible(true);}
    public void onSurfaceTextureSizeChanged(SurfaceTexture t,int w,int h){loop.size();}
    public boolean onSurfaceTextureDestroyed(SurfaceTexture t){loop.detach(false);return false;}
    public void onSurfaceTextureUpdated(SurfaceTexture t){frames.incrementAndGet();}
    public void update(Field f){loop.update(f);}
    public void choose(){throw new AssertionError("No wallpaper change in diagnostic mode");}
    void ui(Runnable r){
        check.runOnMainSync(()->{try{r.run();}catch(Throwable e){problem=e;}});
        if(problem!=null)throw new RuntimeException(problem);
    }
    void run(){
        Context ctx=check.ctx;
        HandlerThread sink=new HandlerThread("PrivateDisplay");sink.start();
        DisplayManager dm=ctx.getSystemService(DisplayManager.class);
        try(ImageReader pipe=ImageReader.newInstance(968,2376,PixelFormat.RGBA_8888,3)){
            pipe.setOnImageAvailableListener(r->{try(Image im=r.acquireLatestImage()){}},new Handler(sink.getLooper()));
            VirtualDisplay display=dm.createVirtualDisplay("Veil test",968,2376,420,pipe.getSurface(),
                DisplayManager.VIRTUAL_DISPLAY_FLAG_OWN_CONTENT_ONLY|DisplayManager.VIRTUAL_DISPLAY_FLAG_PRESENTATION);
            Check.check(display!=null,"display");
            try{
                ui(()->{
                    host=new Presentation(ctx,display.getDisplay(),R.style.Night);
                    Context sc=host.getContext();
                    view=new TextureView(sc);panel=new Glass(sc,view,this);
                    loop=new Loop(sc,panel.field,false,()->problem=new AssertionError("EGL"));
                    view.setSurfaceTextureListener(this);host.setContentView(panel);host.show();
                });
                for(int k=0;k<3;k++){
                    int before=frames.get();
                    if(k>0)display.resize(k==1?1856:968,k==1?2160:2376,420);
                    if(k==1)ui(()->panel.pick(13));
                    if(k==2)ui(()->panel.pick(12));
                    for(int tick=0;tick<60&&frames.get()-before<7&&problem==null;tick++)SystemClock.sleep(65);
                    boolean side=k==1;
                    ui(()->{
                        check.log("TextureView "+panel.getWidth()+"x"+panel.getHeight()+" side="+panel.wide+" new frames="+(frames.get()-before));
                        Check.check(panel.wide==side&&view.isAvailable()&&frames.get()-before>=3,"live reflow");
                        Bitmap b=view.getBitmap(160,160);Check.check(b!=null,"live read");
                        int max=0,min=765;
                        for(int y=0;y<160;y++)for(int x=0;x<160;x++){
                            int rgb=b.getPixel(x,y),lum=Color.red(rgb)+Color.green(rgb)+Color.blue(rgb);
                            max=Math.max(max,lum);min=Math.min(min,lum);
                        }
                        Check.check(max-min>60,"live contrast");b.recycle();
                    });
                }
            }finally{
                check.runOnMainSync(()->{
                    if(host!=null)host.dismiss();if(loop!=null)loop.finish();
                });display.release();
            }
        }finally{sink.quitSafely();}
    }
}
