// SPDX-License-Identifier: MIT
package studio.fallenstar.aetherveil;

import android.app.WallpaperInfo;
import android.app.WallpaperManager;
import android.content.Context;
import android.content.SharedPreferences;
import android.os.Build;
import static android.app.WallpaperManager.FLAG_SYSTEM;
import static android.app.WallpaperManager.FLAG_LOCK;

/** The gallery edits one draft. Only a confirmed destination receives a copy. */
final class Destinations {
    static final int HOME=FLAG_SYSTEM, LOCK=FLAG_LOCK, BOTH=HOME|LOCK;
    final SharedPreferences draft,home,lock;
    final Context context;

    Destinations(Context c){
        context=c;
        draft=c.getSharedPreferences(Field.FILE,Context.MODE_PRIVATE);
        home=c.getSharedPreferences(Field.FILE+".home",Context.MODE_PRIVATE);
        lock=c.getSharedPreferences(Field.FILE+".lock",Context.MODE_PRIVATE);
        // Upgrade an installed wallpaper before the first edit, including when
        // the gallery starts before the wallpaper service after a package update.
        if(!home.contains("art")||!lock.contains("art")){
            Field saved=Field.read(draft);
            if(!home.contains("art"))saved.save(home);
            if(!lock.contains("art"))saved.save(lock);
        }
    }
    static int role(int flags,boolean locked){
        int which=flags&BOTH; // Preserve Android's low bits on OEM foldable displays.
        if(which==LOCK || (which==BOTH && locked))return LOCK;
        return HOME;
    }
    SharedPreferences forEngine(boolean preview,int flags,boolean locked){
        return preview?draft:role(flags,locked)==LOCK?lock:home;
    }
    void apply(int flags,Field snapshot){
        if((flags&HOME)!=0)snapshot.save(home);
        if((flags&LOCK)!=0)snapshot.save(lock);
    }
    int id(int flag){
        try{return WallpaperManager.getInstance(context).getWallpaperId(flag);}
        catch(RuntimeException unavailable){return -1;}
    }
    boolean owns(int flag){
        if(Build.VERSION.SDK_INT<34 && flag==LOCK)return false;
        try{
            WallpaperManager wm=WallpaperManager.getInstance(context);
            WallpaperInfo info=Build.VERSION.SDK_INT>=34?wm.getWallpaperInfo(flag):wm.getWallpaperInfo();
            return info!=null&&context.getPackageName().equals(info.getPackageName())
                   &&VeilWallpaper.class.getName().equals(info.getServiceName());
        }catch(RuntimeException unavailable){return false;}
    }
    int installed(){
        if(Build.VERSION.SDK_INT<34)return owns(HOME)?HOME:0;
        return (owns(HOME)?HOME:0)|(owns(LOCK)?LOCK:0);
    }
    // Some system pickers don't supply onApplyWallpaper. An old combined
    // background can be moved from home to lock while assigning home only.
    static int changed(int beforeHome,int beforeLock,int homeId,int lockId,int ours){
        int result=0;
        if(homeId>0&&homeId!=beforeHome)result|=HOME;
        if(lockId>0&&lockId!=beforeLock&&lockId!=beforeHome)result|=LOCK;
        if(result==BOTH&&homeId!=lockId&&(ours&BOTH)==BOTH)return 0;
        return result&ours;
    }
}
