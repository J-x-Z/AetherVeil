// SPDX-License-Identifier: MIT
package studio.fallenstar.aetherveil;

import android.app.Activity;
import android.app.AlertDialog;
import static studio.fallenstar.aetherveil.Destinations.*;
import android.app.WallpaperManager;
import android.content.*;
import android.content.res.Configuration;
import android.graphics.*;
import android.os.*;
import android.view.*;
import android.widget.*;

/** No storage or network permission. The last action always belongs to
 * Android's wallpaper picker. Opening this activity never activates a service. */
public final class Gallery extends Activity implements TextureView.SurfaceTextureListener,Glass.Target {
    private Loop loop;
    private Glass glass;
    private TextureView surface;
    private boolean running;
    @Override protected void onCreate(Bundle b){
        super.onCreate(b);
        if(b!=null){beforeHome=b.getInt("oldHome",-1);beforeLock=b.getInt("oldLock",-1);}
        getWindow().setStatusBarColor(Color.TRANSPARENT);
        getWindow().setNavigationBarColor(Color.TRANSPARENT);
        if(Build.VERSION.SDK_INT>=30)getWindow().setDecorFitsSystemWindows(false);
        else getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_LAYOUT_STABLE|View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN|View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
        surface=new TextureView(this);surface.setOpaque(true);
        glass=new Glass(this,surface,this);
        loop=new Loop(this,glass.field,false,()->runOnUiThread(()->{
            if(!isFinishing()&&!isDestroyed())Toast.makeText(this,"暂时无法创建图形表面，请重新打开预览",Toast.LENGTH_LONG).show();
        }));
        surface.setSurfaceTextureListener(this);
        glass.setOnApplyWindowInsetsListener((v,insets)->{
            if(Build.VERSION.SDK_INT>=30){
                Insets pad=insets.getInsets(WindowInsets.Type.systemBars()|WindowInsets.Type.displayCutout());
                v.setPadding(pad.left,pad.top,pad.right,pad.bottom);
            }else v.setPadding(insets.getSystemWindowInsetLeft(),insets.getSystemWindowInsetTop(),insets.getSystemWindowInsetRight(),insets.getSystemWindowInsetBottom());
            return insets;
        });
        setContentView(glass);
        if(b==null)glass.post(()->glass.open(false));
    }
    @Override public void update(Field next){loop.update(next);}
    @Override public void rehearse(boolean half){
        loop.rehearse(half);
        Toast.makeText(this,half?"半点预演 · 10 秒":"整点预演 · 16 秒",Toast.LENGTH_SHORT).show();
    }
    static final int PICKER=51;
    private int beforeHome=-1,beforeLock=-1;
    @Override protected void onSaveInstanceState(Bundle b){
        b.putInt("oldHome",beforeHome);b.putInt("oldLock",beforeLock);
        super.onSaveInstanceState(b);
    }
    @Override public void choose(){
        Destinations state=new Destinations(this);
        int flags=state.installed();
        if(flags==0){preview(state);return;}
        final int[] options=flags==BOTH?new int[]{HOME,LOCK,BOTH,0}:new int[]{flags,0};
        String[] labels=new String[options.length];
        for(int i=0;i<labels.length;i++){
            int flag=options[i];
            labels[i]=flag==HOME?"仅主屏幕　·　"+Native.info(Field.read(state.home).style,1):
                      flag==LOCK?"仅锁屏　·　"+Native.info(Field.read(state.lock).style,1):
                      flag==BOTH?"主屏幕和锁屏同时应用":"系统预览与设置…";
        }
        new AlertDialog.Builder(this).setTitle("应用「"+Native.info(glass.field.style,1)+"」")
            .setItems(labels,(dialog,index)->{
                int target=options[index];
                if(target==0||(state.installed()&target)!=target){preview(state);return;}
                state.apply(target,glass.field);
                Toast.makeText(this,target==HOME?"已更新主屏幕":target==LOCK?"已更新锁屏":"已同时更新两处壁纸",Toast.LENGTH_SHORT).show();
            }).setNegativeButton("取消",null).show();
    }
    private void preview(Destinations state){
        glass.field.save(state.draft);
        beforeHome=state.id(HOME);beforeLock=state.id(LOCK);
        ComponentName cmp=new ComponentName(this,VeilWallpaper.class);
        Intent preview=new Intent(WallpaperManager.ACTION_CHANGE_LIVE_WALLPAPER);
        preview.putExtra(WallpaperManager.EXTRA_LIVE_WALLPAPER_COMPONENT,cmp);
        try{startActivityForResult(preview,PICKER);}
        catch(ActivityNotFoundException absent){
            try{startActivityForResult(new Intent(WallpaperManager.ACTION_LIVE_WALLPAPER_CHOOSER),PICKER);}
            catch(ActivityNotFoundException missing){Toast.makeText(this,"请在系统的动态壁纸中选择 Aether Veil",Toast.LENGTH_LONG).show();}
        }
    }
    @Override protected void onActivityResult(int request,int result,Intent data){
        super.onActivityResult(request,result,data);
        if(request!=PICKER)return;
        Destinations state=new Destinations(this);
        int our=state.installed();
        int changed=Destinations.changed(beforeHome,beforeLock,state.id(HOME),state.id(LOCK),our);
        if(changed==0 && result==RESULT_OK && (our==HOME||our==LOCK))changed=our;
        if(changed!=0)state.apply(changed,Field.read(state.draft));
        beforeHome=beforeLock=-1;
    }
    @Override protected void onResume(){super.onResume();running=true;glass.animateSky(true);loop.visible(true);}
    @Override protected void onPause(){running=false;loop.visible(false);glass.animateSky(false);super.onPause();}
    @Override protected void onDestroy(){
        surface.setSurfaceTextureListener(null);
        // Return ownership of any attached SurfaceTexture to TextureView.
        loop.detach(true);loop.finish();glass.end();super.onDestroy();
    }
    @Override public void onConfigurationChanged(Configuration c){
        super.onConfigurationChanged(c);
        glass.requestLayout();glass.requestApplyInsets();loop.size();
    }
    @Override public void onSurfaceTextureAvailable(SurfaceTexture t,int w,int h){
        loop.attach(new Surface(t),t);loop.visible(running);
    }
    @Override public void onSurfaceTextureSizeChanged(SurfaceTexture t,int w,int h){loop.size();}
    @Override public boolean onSurfaceTextureDestroyed(SurfaceTexture t){loop.detach(false);return false;}
    @Override public void onSurfaceTextureUpdated(SurfaceTexture t){}
}
