// SPDX-License-Identifier: MIT
package studio.fallenstar.aetherveil;

import android.content.SharedPreferences;
import android.os.SystemClock;

/** Both the Engine and Activity use the same immutable snapshot per frame. */
final class Field {
    static final String FILE="aether-veil";
    static double clock(){return SystemClock.elapsedRealtimeNanos()*.000000001;}
    final int style,fps;
    final boolean dim,frozen;
    final float yaw,pitch,zoom;
    final double origin,start;
    Field(int k,int rate,boolean dark,boolean pause,float x,float y,float z,double t,double since){
        style=k;fps=rate;dim=dark;frozen=pause;yaw=x;pitch=y;zoom=z;origin=t;start=since;
    }
    double phase(){return origin+(frozen?0:Math.max(0,clock()-start));}
    static Field read(SharedPreferences p){
        int k=p.getInt("art",Native.FIRST);if(k<0||k>=Native.COUNT)k=Native.FIRST;
        int rate=p.getInt("fps",24);if(rate!=15&&rate!=24&&rate!=30)rate=24;
        double origin=Double.longBitsToDouble(p.getLong("origin",Double.doubleToLongBits(Native.phase(k))));
        double anchor=Double.longBitsToDouble(p.getLong("start",Double.doubleToLongBits(clock())));
        if(!Double.isFinite(origin)||origin<0)origin=Native.phase(k);
        if(!Double.isFinite(anchor)||anchor<0||anchor>clock())anchor=clock();
        return new Field(k,rate,p.getBoolean("dim",false),p.getBoolean("freeze",false),
            p.getFloat("x"+k,0),p.getFloat("y"+k,0),p.getFloat("z"+k,1),origin,anchor);
    }
    void save(SharedPreferences p){
        p.edit().putInt("art",style).putInt("fps",fps).putBoolean("dim",dim).putBoolean("freeze",frozen)
            .putLong("origin",Double.doubleToLongBits(origin)).putLong("start",Double.doubleToLongBits(start))
            .putFloat("x"+style,yaw).putFloat("y"+style,pitch).putFloat("z"+style,zoom).apply();
    }
    Field pick(int k,SharedPreferences p){
        if(k==style)return this;
        return new Field(k,fps,dim,frozen,p.getFloat("x"+k,0),p.getFloat("y"+k,0),p.getFloat("z"+k,1),Native.phase(k),clock());
    }
    Field move(float x,float y,float z){
        return new Field(style,fps,dim,frozen,(float)Math.IEEEremainder(x,2*Math.PI),
            Math.max(-1.5f,Math.min(1.5f,y)),Math.max(.52f,Math.min(2.2f,z)),origin,start);
    }
    Field tune(int rate,boolean dark,boolean hold){
        return new Field(style,rate,dark,hold,yaw,pitch,zoom,phase(),clock());
    }
}
