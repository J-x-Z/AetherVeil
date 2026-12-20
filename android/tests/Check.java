// SPDX-License-Identifier: MIT
// This file and the Instrumentation declaration are excluded from the app.
package studio.fallenstar.aetherveil;
import android.app.*;
import android.content.*;
import android.graphics.*;
import android.os.*;
import android.view.*;
import android.widget.*;
import android.media.ImageReader;
import android.media.Image;
import java.io.*;
import java.util.concurrent.*;
import java.util.concurrent.atomic.AtomicInteger;

public final class Check extends Instrumentation {
    Context ctx;
    final StringBuilder notes=new StringBuilder();
    void log(String line){notes.append(line).append('\n');android.util.Log.i("VeilCheck",line);}
    static void check(boolean ok,String reason){if(!ok)throw new AssertionError(reason);}
    public void onCreate(Bundle b){super.onCreate(b);start();}
    void save(Bitmap b,String name){
        try(FileOutputStream out=ctx.openFileOutput(name+".jpg",Context.MODE_PRIVATE)){
            check(b.compress(Bitmap.CompressFormat.JPEG,88,out),"jpg");
        }catch(IOException e){throw new RuntimeException(e);}
    }
    void destinations(){
        Field first=new Field(0,24,false,false,.08f,.13f,1.13f,1.4,Field.clock());
        Field second=new Field(12,15,true,true,.63f,.2f,1.5f,26,Field.clock());
        Field draft=new Field(13,30,false,false,0,0,1,0,Field.clock());
        for(String end:new String[]{"",".home",".lock"})ctx.getSharedPreferences(Field.FILE+end,0).edit().clear().commit();
        first.save(ctx.getSharedPreferences(Field.FILE,0));
        Destinations d=new Destinations(ctx);
        draft.save(d.draft);
        check(Field.read(d.forEngine(true,17,false)).style==13,"preview");
        check(Field.read(d.home).style==0&&Field.read(d.lock).style==0,"migration/cancel");
        d.apply(0x12,second);
        check(Field.read(d.forEngine(false,17,false)).style==0&&Field.read(d.forEngine(false,18,true)).style==12,"cover lock only");
        check(Field.read(d.home).zoom==1.13f&&Field.read(d.lock).frozen&&Field.read(d.lock).dim,"independent pose");
        d.apply(5,draft);d=new Destinations(ctx);
        check(Field.read(d.forEngine(false,5,false)).style==13&&Field.read(d.forEngine(false,6,false)).style==12,"home only/restart");
        check(Field.read(d.forEngine(false,3,false)).style==13&&Field.read(d.forEngine(false,3,true)).style==12,"combined engine");
        d.apply(0,first);check(Field.read(d.home).style==13&&Field.read(d.lock).style==12,"unknown does not write");
        d.apply(3,first);check(Field.read(d.home).style==0&&Field.read(d.lock).style==0,"both");
        check(Destinations.changed(10,-1,11,10,3)==1&&Destinations.changed(10,12,10,13,3)==2
                &&Destinations.changed(10,11,10,11,3)==0&&Destinations.changed(10,11,12,12,3)==3,"picker destinations");
        log("profiles PASS migration / preview / cancel / home / lock / both / reassignment / restart");
    }
    void opening(){
        long s=Native.onset(0,true);
        Bitmap b=Bitmap.createBitmap(420,420,Bitmap.Config.ARGB_8888);
        float[] op=new float[3];
        for(double t:new double[]{.2,1.1,1.63}){
            check(Native.advance(s,b,t,op)==1&&op[0]>.01f,"opening");
            int hits=0;
            for(int j=0;j<420;j+=3)for(int i=0;i<420;i+=3)if((b.getPixel(i,j)>>>24)>40)hits++;
            check(hits>32,"transparent frame");log("launch "+t+" samples "+hits);
        }
        check(Native.advance(s,b,2.1,op)==2,"finish");Native.dismiss(s);b.recycle();
    }
    void preview(Device engine,int w,int h,int k,String name){
        // Same ViewGroup and breakpoint as the app. The only extra layer is
        // an ImageView carrying the EGL test surface for the offscreen read.
        Glass[] ref=new Glass[1];ImageView[] shown=new ImageView[1];Throwable[] failure=new Throwable[1];
        runOnMainSync(()->{
            try{
                ImageView art=new ImageView(ctx);shown[0]=art;art.setScaleType(ImageView.ScaleType.FIT_XY);
                Glass root=new Glass(ctx,art,new Glass.Target(){public void update(Field next){}public void choose(){throw new AssertionError("must not activate");}});
                for(Bitmap image:root.images)check(image!=null&&image.getWidth()>60,"missing gallery thumbnail");
                ref[0]=root;
                root.setPadding(0,72,0,68);
                root.group(k<13?0:1);root.field=new Field(k,24,false,false,0,0,1,0,Field.clock());root.refresh();
                root.measure(View.MeasureSpec.makeMeasureSpec(w,View.MeasureSpec.EXACTLY),View.MeasureSpec.makeMeasureSpec(h,View.MeasureSpec.EXACTLY));
                root.layout(0,0,w,h);
                check(root.wide==(w>1500),"breakpoint");
                check(root.apply.getBottom()<=h-68&&root.surface.getWidth()>200&&root.surface.getHeight()>200,"layout");
                check(root.row.getChildCount()==(k==12?13:9),"count");
                if(!root.wide)check(root.horizontal.getVisibility()==View.VISIBLE,"row");
                else check(root.vertical.getVisibility()==View.VISIBLE,"stack");
            }catch(Throwable t){failure[0]=t;}
        });
        if(failure[0]!=null)throw new RuntimeException(failure[0]);
        int width=shown[0].getWidth(),height=shown[0].getHeight();
        engine.bind(null,width,height);
        check(Native.frame(engine.gpu,width,height,k,.75,0,0,1,false,.48f,1300000,-1),"panel scene");
        int[] pixels=Native.read(width,height);check(pixels!=null,"preview readback");
        Bitmap frame=Bitmap.createBitmap(pixels,width,height,Bitmap.Config.ARGB_8888);
        runOnMainSync(()->{
            try{
                shown[0].setImageBitmap(frame);Glass root=ref[0];
                Bitmap picture=Bitmap.createBitmap(w,h,Bitmap.Config.ARGB_8888);
                root.draw(new Canvas(picture));save(picture,"ui-"+name);
                for(View control:new View[]{root.groupA,root.groupB,root.rate,root.apply}){
                    int found=0;
                    for(int y=control.getTop()+3;y<control.getBottom()-3;y+=2)for(int x=control.getLeft()+4;x<control.getRight()-4;x+=2){
                        int colour=picture.getPixel(x,y);if(Color.red(colour)>165&&Color.green(colour)>170&&Color.blue(colour)>180)found++;
                    }
                    check(found>20,"missing control label: "+((TextView)control).getText()+" "+found);
                }
                picture.recycle();
                root.next.performClick();check(root.field.style==Native.step(k,1),"next");
                root.back.performClick();check(root.field.style==k,"previous");
                root.motion.performClick();check(root.field.frozen,"pause");root.motion.performClick();
                root.expand.performClick();check(root.focus,"focus");root.expand.performClick();
                root.end();
            }catch(Throwable t){failure[0]=t;}
        });
        frame.recycle();
        if(failure[0]!=null)throw new RuntimeException(failure[0]);
        log("panel "+w+"x"+h+" scene "+width+"x"+height+" "+name+" PASS");
    }
    void chimes(Device d){
        int w=432,h=272;
        d.bind(null,w,h);
        for(int k=0;k<Native.COUNT;k++){
            int[] idle=null;int differs=0;
            for(double seconds:new double[]{63,8,1805,16}){
                check(Native.frame(d.gpu,w,h,k,2,0,0,1,false,.42f,0,seconds),"clock draw");
                int[] pixels=Native.read(w,h);
                if(idle==null){idle=pixels;continue;}
                int changed=0;
                for(int i=0;i<pixels.length;i++)if(idle[i]!=pixels[i])changed++;
                if(k<Native.SPACE && seconds!=16){
                    check(changed>500,"effect missing "+k+" @"+seconds);differs++;
                }else check(changed==0,"effect leaked "+k+" @"+seconds);
            }
            check(differs==(k<Native.SPACE?2:0),"clock cases");
        }
        log("clock PASS 13 spatial hour + half, 9 flat unchanged, endpoint unchanged");
    }
    void performance(Device d,int k,int w,int h){
        d.bind(null,w,h);
        final int n=15;
        for(int j=0;j<4;j++)check(Native.frame(d.gpu,w,h,k,j*.04,0,0,1,false,.55f,1520000,-1),"warmup");
        Native.finish();long then=System.nanoTime();
        for(int j=0;j<n;j++)check(Native.frame(d.gpu,w,h,k,.2+j/24.,0,0,1,false,.55f,1520000,-1),"draw");
        Native.finish();double ms=(System.nanoTime()-then)/(n*1000000.);
        log(Native.info(k,0)+" "+w+"x"+h+" mean ms="+String.format(java.util.Locale.US,"%.2f",ms));
        int[] p=Native.read(w,h);check(p!=null,"surface readback");
        Bitmap pic=Bitmap.createBitmap(p,w,h,Bitmap.Config.ARGB_8888);
        save(pic,"wall-"+k+"-"+w);pic.recycle();
    }
    void surface()throws Exception{
        HandlerThread handler=new HandlerThread("CheckFrame");handler.start();
        AtomicInteger frames=new AtomicInteger(0);AtomicInteger errors=new AtomicInteger(0);
        Field f=new Field(12,24,false,false,0,0,1,0,Field.clock());
        Loop loop=new Loop(ctx,f,true,errors::incrementAndGet);
        try{
            for(int[] size:new int[][]{{484,1188},{928,1080},{484,1188}}){
                try(ImageReader pipe=ImageReader.newInstance(size[0],size[1],PixelFormat.RGBA_8888,3)){
                    CountDownLatch latch=new CountDownLatch(3);
                    pipe.setOnImageAvailableListener(r->{try(Image a=r.acquireLatestImage()){if(a!=null){frames.incrementAndGet();latch.countDown();}}},new Handler(handler.getLooper()));
                    loop.attach(pipe.getSurface(),null);loop.visible(true);
                    check(latch.await(6,TimeUnit.SECONDS),"wallpaper EGL window");
                    loop.visible(false);SystemClock.sleep(130);
                    int prev=frames.get();SystemClock.sleep(135);check(frames.get()==prev,"hidden running");
                    loop.detach(true);
                }
            }
        }finally{loop.finish();handler.quitSafely();}
        check(errors.get()==0,"window error");log("surface x3 pause/resume/rebind frames="+frames.get()+" errors="+errors.get());
    }
    @Override public void onStart(){
        ctx=new ContextWrapper(getTargetContext()){
            @Override public SharedPreferences getSharedPreferences(String n,int m){
                return super.getSharedPreferences("test-"+n,m);
            }
        };int result=Activity.RESULT_CANCELED;Bundle data=new Bundle();
        try{
            log("Aether Veil "+Build.MODEL+" API "+Build.VERSION.SDK_INT);
            destinations();opening();
            if(Build.VERSION.SDK_INT>=34){
                WallpaperManager wm=WallpaperManager.getInstance(ctx);
                try{
                    for(int dest:new int[]{1,2}){
                        WallpaperInfo info=wm.getWallpaperInfo(dest);
                        log("role "+dest+" system exposes Veil="+(info!=null&&VeilWallpaper.class.getName().equals(info.getServiceName()))+" has id="+(wm.getWallpaperId(dest)>0));
                    }
                }catch(RuntimeException hidden){log("role access blocked by picker");}
            }
            try(Device d=new Device()){
                d.bind(null,532,332);log(Native.driver());
                int passed=0;for(int k=0;k<Native.COUNT;k++){
                    String v=Native.verify(d.gpu,k,532,332);log(v);if(v!=null&&v.contains(" ok "))passed++;
                }
                log("motion passed "+passed);chimes(d);
                for(int w:new int[]{968,1856}){
                    int h=w==968?2376:2160;
                    for(int k:new int[]{12,13})performance(d,k,w,h);
                    preview(d,w,h,w==968?12:13,w==968?"folded":"open");
                }
            }
            surface();new LivePanel(this).run();
            check(!notes.toString().contains("FAIL"),"motion");log("PASS 22/22");result=Activity.RESULT_OK;
        }catch(Throwable e){log(android.util.Log.getStackTraceString(e));}
        finally{
            ctx.getSharedPreferences(Field.FILE,Context.MODE_PRIVATE).edit().clear().commit();
            try(FileOutputStream out=ctx.openFileOutput("test.log",Context.MODE_PRIVATE)){out.write(notes.toString().getBytes("UTF-8"));}catch(IOException ignored){}
            data.putString("stream","\n"+notes.toString());finish(result,data);
        }
    }
}
