// SPDX-License-Identifier: MIT
package studio.fallenstar.aetherveil;

import android.app.KeyguardManager;
import android.app.wallpaper.WallpaperDescription;
import android.content.*;
import android.os.Build;
import android.service.wallpaper.WallpaperService;
import android.view.SurfaceHolder;
import java.io.FileDescriptor;
import java.io.PrintWriter;
import static studio.fallenstar.aetherveil.Destinations.*;

/** One live engine follows one destination. Editors and previews use the draft. */
public final class VeilWallpaper extends WallpaperService {
    @Override public Engine onCreateEngine(){
        return Build.VERSION.SDK_INT>=36?new DescribedEngine():new VeilEngine();
    }
    class VeilEngine extends Engine implements SharedPreferences.OnSharedPreferenceChangeListener {
        final Destinations state=new Destinations(VeilWallpaper.this);
        final KeyguardManager keys=getSystemService(KeyguardManager.class);
        SharedPreferences settings;
        Loop renderer;
        int flags;
        boolean tracking;
        final BroadcastReceiver guard=new BroadcastReceiver(){
            @Override public void onReceive(Context c,Intent event){sync();}
        };
        void sync(){
            boolean combined=!isPreview() && flags==BOTH;
            if(combined!=tracking){
                if(combined){
                    IntentFilter filter=new IntentFilter(Intent.ACTION_USER_PRESENT);
                    filter.addAction(Intent.ACTION_SCREEN_OFF);filter.addAction(Intent.ACTION_SCREEN_ON);
                    if(Build.VERSION.SDK_INT>=33)registerReceiver(guard,filter,Context.RECEIVER_NOT_EXPORTED);
                    else registerReceiver(guard,filter);
                }else unregisterReceiver(guard);
                tracking=combined;
            }
            SharedPreferences next=state.forEngine(isPreview(),flags,combined&&keys!=null&&keys.isKeyguardLocked());
            if(settings==next)return;
            if(settings!=null)settings.unregisterOnSharedPreferenceChangeListener(this);
            settings=next;
            settings.registerOnSharedPreferenceChangeListener(this);
            if(renderer!=null)renderer.update(Field.read(settings));
        }
        @Override public void onCreate(SurfaceHolder h){
            super.onCreate(h);setTouchEventsEnabled(false);setOffsetNotificationsEnabled(false);
            flags=Build.VERSION.SDK_INT>=34?(getWallpaperFlags()&BOTH):HOME;
            sync();renderer=new Loop(VeilWallpaper.this,Field.read(settings),true,null);
        }
        @Override public void onWallpaperFlagsChanged(int which){
            flags=which&BOTH;if(renderer!=null)sync();
        }
        @Override public void onSharedPreferenceChanged(SharedPreferences p,String key){
            if(p==settings&&renderer!=null)renderer.update(Field.read(p));
        }
        @Override public void onVisibilityChanged(boolean v){
            if(v)sync();
            if(renderer!=null)renderer.visible(v);
        }
        @Override public void onSurfaceCreated(SurfaceHolder h){super.onSurfaceCreated(h);renderer.attach(h.getSurface(),null);}
        @Override public void onSurfaceChanged(SurfaceHolder h,int fmt,int w,int height){
            super.onSurfaceChanged(h,fmt,w,height);renderer.size();
        }
        @Override public void onSurfaceRedrawNeeded(SurfaceHolder holder){renderer.size();}
        @Override public void onSurfaceDestroyed(SurfaceHolder h){renderer.detach(true);super.onSurfaceDestroyed(h);}
        @Override public void onDestroy(){
            if(tracking)unregisterReceiver(guard);
            if(settings!=null)settings.unregisterOnSharedPreferenceChangeListener(this);
            if(renderer!=null)renderer.finish();
            super.onDestroy();
        }
        @Override protected void dump(String prefix,FileDescriptor fd,PrintWriter out,String[] args){
            super.dump(prefix,fd,out,args);
            out.println(prefix+"Veil profile="+(settings==state.home?"home":settings==state.lock?"lock":"draft")+" flags="+flags);
        }
    }
    // Keep the API 36 class out of the legacy Engine's method signatures.
    final class DescribedEngine extends VeilEngine {
        @Override public WallpaperDescription onApplyWallpaper(int which){
            if(!isPreview()||(which&BOTH)==0)return null;
            Field field=Field.read(state.draft);
            state.apply(which,field);
            return new WallpaperDescription.Builder().setId("veil-"+(which&BOTH)+"-"+Native.info(field.style,0))
                    .setTitle(Native.info(field.style,1)).build();
        }
    }
}
