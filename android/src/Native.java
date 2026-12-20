// SPDX-License-Identifier: MIT
package studio.fallenstar.aetherveil;
final class Native {
    static {System.loadLibrary("aetherveil");}
    static final int COUNT=22, SPACE=13, FIRST=12;
    static native String info(int k,int field);
    static native int item(int group,int index);
    static native int step(int style,int delta);
    static native double phase(int k);
    static native boolean sky(int[] pixels,int w,int h,double time,double pulse);
    static native long open();
    static native boolean frame(long handle,int w,int h,int k,double time,float yaw,float pitch,float zoom,boolean dim,float density,int budget,double secondWithinHour);
    static native void close(long handle);
    static native String driver();
    static native int[] read(int w,int h);
    static native String verify(long handle,int k,int w,int h);
    static native void finish();
    static native long onset(double now,boolean motion);
    static native int advance(long handle,android.graphics.Bitmap icon,double now,float[] state);
    static native void dismiss(long handle);
    private Native(){}
}
