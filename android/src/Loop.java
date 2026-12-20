// SPDX-License-Identifier: MIT
package studio.fallenstar.aetherveil;

import android.content.Context;
import android.os.*;
import android.view.Surface;
import android.util.Log;
import android.graphics.SurfaceTexture;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;

/** All surface operations, including recovery from a fold, are serialized. */
final class Loop {
    final HandlerThread thread=new HandlerThread("Aether-GLES",android.os.Process.THREAD_PRIORITY_DISPLAY);
    final Handler queue;
    final PowerManager power;
    final boolean wallpaper;
    final Runnable failed;
    Device device;
    Surface surface;
    SurfaceTexture texture;
    Field field;
    boolean active,dead;
    int retries;
    long deadline;
    double rehearsal=-1;
    boolean halfHour;
    Loop(Context context,Field initial,boolean wall,Runnable onFailure){
        wallpaper=wall;field=initial;failed=onFailure;
        power=context.getSystemService(PowerManager.class);
        thread.start();queue=new Handler(thread.getLooper());
    }
    private void release(){
        queue.removeCallbacks(paint);
        if(device!=null){device.close();device=null;}
    }
    private void drop(){
        release();
        if(texture!=null){
            if(surface!=null)surface.release();
            texture.release();
        }
        texture=null;surface=null;
    }
    private final Runnable cool=this::release;
    private void request(){
        queue.removeCallbacks(cool);queue.removeCallbacks(paint);deadline=0;
        if(active&&surface!=null&&!dead)queue.post(paint);
    }
    private final Runnable paint=new Runnable(){
        public void run(){
            if(dead||!active||surface==null||!surface.isValid())return;
            try{
                if(device==null){device=new Device();device.bind(surface,0,0);}
                if(device.width<32||device.height<32){device.measure();queue.postDelayed(this,100);return;}
                boolean conserve=power.isPowerSaveMode()||power.getCurrentThermalStatus()>=PowerManager.THERMAL_STATUS_MODERATE||field.fps<=15;
                int fps=conserve?15:field.fps;
                float density=conserve?.30f:(wallpaper?.55f:.48f);
                int budget=conserve?840000:wallpaper?1520000:1300000;
                double local=field.frozen?-1:-2;
                if(!wallpaper&&rehearsal>=0){
                    double age=Field.clock()-rehearsal;
                    if(field.frozen||age>=(halfHour?10:16))rehearsal=-1;
                    else local=age+(halfHour?1800:0);
                }
                device.draw(field,density,budget,local);device.present();retries=0;
                if(!field.frozen){
                    long now=System.nanoTime(),step=1000000000L/fps;
                    if(deadline==0||now-deadline>step*2)deadline=now;
                    deadline+=step;
                    queue.postDelayed(this,Math.max(1,(deadline-now+500000)/1000000));
                }
            }catch(RuntimeException e){
                Log.e("VeilGL","surface",e);release();
                if(++retries<=2&&active&&surface!=null)queue.postDelayed(this,220L*retries);
                else if(failed!=null)failed.run();
            }
        }
    };
    void attach(Surface s,SurfaceTexture owned){
        queue.post(()->{
            if(surface!=s){drop();surface=s;texture=owned;}
            else release();
            retries=0;request();
        });
    }
    void size(){queue.post(()->{
        if(device!=null)try{device.measure();}catch(RuntimeException e){release();}
        retries=0;request();
    });}
    void rehearse(boolean half){queue.post(()->{
        if(wallpaper||field.frozen||field.style>=Native.SPACE)return;
        rehearsal=Field.clock();halfHour=half;request();
    });}
    void update(Field next){queue.post(()->{
        if(field.style!=next.style||next.frozen)rehearsal=-1;
        field=next;request();
    });}
    void visible(boolean show){queue.post(()->{
        active=show;request();if(!show)queue.postDelayed(cool,7000);
    });}
    void detach(boolean wait){
        CountDownLatch latch=new CountDownLatch(1);
        if(!queue.post(()->{drop();latch.countDown();}))return;
        if(wait)try{latch.await(900,TimeUnit.MILLISECONDS);}catch(InterruptedException interrupted){Thread.currentThread().interrupt();}
    }
    void finish(){queue.post(()->{dead=true;queue.removeCallbacksAndMessages(null);drop();thread.quitSafely();});}
}
