// SPDX-License-Identifier: MIT
package studio.fallenstar.aetherveil;
import android.animation.ValueAnimator;
import android.content.*;
import android.graphics.*;
import android.graphics.drawable.*;
import android.os.SystemClock;
import android.text.TextUtils;
import android.util.*;
import android.view.*;
import android.widget.*;
import java.util.*;

/** Responsive AetherGlass controls. The preview view and live register are
 * retained when the row of covers becomes a sidebar on a larger display. */
final class Glass extends ViewGroup {
    interface Target {void update(Field state);void choose();default void rehearse(boolean half){}}
    static final int WHITE=0xffeff5ff,MUTED=0xffadbed6,ICE=0xffafd6ff;
    final SharedPreferences settings;
    final View surface,frame,sidebar,tabs,bar;
    final Target target;
    final TextView brand,name,english,hint,stats,groupA,groupB,rate,apply,section,count;
    final ImageView logo;
    final Glyph motion,moon,chime,reset,expand,back,next;
    final ScrollView vertical;
    final HorizontalScrollView horizontal;
    final LinearLayout stack,row;
    final Bitmap[] images=new Bitmap[Native.COUNT];
    final double birth=Field.clock();
    final int[] sky=new int[264*420];
    final Bitmap light=Bitmap.createBitmap(264,420,Bitmap.Config.ARGB_8888);
    final Paint brush=new Paint(Paint.ANTI_ALIAS_FLAG|Paint.FILTER_BITMAP_FLAG);
    final IdentityHashMap<View,Rect> slots=new IdentityHashMap<>();
    final Welcome welcome;
    Field field;
    int tab;
    float d;
    boolean wide,focus,running;
    double impulse;
    int dp(float n){return Math.round(n*d);}
    GradientDrawable shape(int fill,float r,int border){
        GradientDrawable g=new GradientDrawable();g.setColor(fill);g.setCornerRadius(dp(r));
        if(border!=0)g.setStroke(Math.max(1,dp(.8f)),border);return g;
    }
    <T extends View> T add(T v){addView(v);return v;}
    View plate(int fill,float r,int border){View v=add(new View(getContext()));v.setBackground(shape(fill,r,border));return v;}
    TextView text(String s,float size,int color,boolean bold){
        TextView t=new TextView(getContext());t.setText(s);t.setTextColor(color);
        t.setTextSize(TypedValue.COMPLEX_UNIT_SP,size);
        t.setTypeface(Typeface.create("sans-serif"+(bold?"-medium":""),Typeface.NORMAL));
        t.setIncludeFontPadding(false);t.setMaxLines(1);t.setHorizontallyScrolling(false);t.setEllipsize(TextUtils.TruncateAt.END);t.setGravity(Gravity.CENTER_VERTICAL|Gravity.START);
        return t;
    }
    TextView button(String s,OnClickListener action){
        TextView t=add(text(s,14,WHITE,true));t.setGravity(Gravity.CENTER);
        t.setOnClickListener(action);t.setFocusable(true);
        return t;
    }
    Glyph glyph(String text,int k,OnClickListener action){
        Glyph g=add(new Glyph(k));g.setContentDescription(text);g.setOnClickListener(action);g.setFocusable(true);return g;
    }
    final class Glyph extends View{
        int kind;
        final Paint line=new Paint(Paint.ANTI_ALIAS_FLAG);
        Glyph(int k){super(Glass.this.getContext());kind=k;line.setStrokeCap(Paint.Cap.ROUND);line.setStrokeJoin(Paint.Join.ROUND);}
        protected void onDraw(Canvas c){
            c.save();c.translate(getWidth()*.5f,getHeight()*.5f);c.scale(d,d);
            if(isPressed()||isFocused()){line.setStyle(Paint.Style.FILL);line.setColor(0x2fa4c5ed);c.drawCircle(0,0,19,line);}
            line.setStyle(Paint.Style.STROKE);line.setColor(WHITE);line.setStrokeWidth(1.85f);
            if(kind==0){
                if(field.frozen){Path p=new Path();p.moveTo(-5,-8);p.lineTo(8,0);p.lineTo(-5,8);p.close();line.setStyle(Paint.Style.FILL);c.drawPath(p,line);}
                else {line.setStrokeWidth(3);c.drawLine(-3.7f,-7,-3.7f,7,line);c.drawLine(3.7f,-7,3.7f,7,line);}
            }else if(kind==1){
                if(field.dim){
                    line.setColor(ICE);c.drawCircle(0,0,5,line);for(int i=0;i<8;i++){c.drawLine(8,0,10,0,line);c.rotate(45);}
                }else{
                    Path p=new Path();p.moveTo(-1,-9);p.cubicTo(-14,-7,-9,11,2,9);p.quadTo(7,8,9,3);
                    p.cubicTo(1,6,-5,-2,-1,-9);p.close();c.drawPath(p,line);
                }
            }else if(kind==2){
                c.drawArc(-8,-8,8,8,210,295,false,line);c.drawLine(-7.5f,-4,-7.5f,-10,line);c.drawLine(-7.5f,-4,-2,-4,line);
            }else if(kind==6){
                c.drawCircle(0,0,9,line);c.drawLine(0,0,0,-5,line);c.drawLine(0,0,4,2,line);
            }else if(kind==3){
                for(int i=0;i<4;i++){float x=focus?4:9,z=focus?10:3;c.drawLine(x,x,z,x,line);c.drawLine(x,x,x,z,line);c.rotate(90);}
            }else{
                int x=kind==4?1:-1;c.drawLine(3*x,-5,-2*x,0,line);c.drawLine(-2*x,0,3*x,5,line);
            }
            c.restore();
        }
    }
    Glass(Context c,View v,Target listener){
        super(c);d=getResources().getDisplayMetrics().density;
        setWillNotDraw(false);settings=new Destinations(c).draft;field=Field.read(settings);tab=field.style<Native.SPACE?0:1;
        target=listener;surface=v;
        sidebar=plate(0x66273047,23,0x35e3f0ff);
        frame=plate(0xe5070b16,24,0x37e1efff);
        add(surface);
        tabs=plate(0x59090f1d,14,0x28c7dfff);
        bar=plate(0x89232f49,21,0x43c1dcf8);
        logo=add(new ImageView(c));logo.setImageResource(R.drawable.veil_mark);logo.setScaleType(ImageView.ScaleType.FIT_CENTER);
        logo.setContentDescription("重播启动动画");logo.setOnClickListener(q->open(true));
        brand=add(text("Aether Veil",20,WHITE,true));
        name=add(text("",18,WHITE,true));english=add(text("",13,ICE,true));
        hint=add(text("",12,MUTED,false));hint.setSingleLine(false);hint.setMaxLines(2);hint.setLineSpacing(dp(2),1);
        stats=add(text("",11,ICE,false));
        section=add(text("壁纸",12,MUTED,true));count=add(text("",12,MUTED,false));count.setGravity(Gravity.CENTER_VERTICAL|Gravity.END);
        groupA=button("3D",q->group(0));groupB=button("2D",q->group(1));
        rate=button("",q->change(field.tune(field.fps==15?24:field.fps==24?30:15,field.dim,field.frozen),true));
        rate.setContentDescription("切换 15、24 或 30 帧");rate.setTextSize(13);
        rate.setBackground(shape(0x5f24334b,12,0x37cadff7));
        moon=glyph("低亮度",1,q->change(field.tune(field.fps,!field.dim,field.frozen),true));
        motion=glyph("定格",0,q->change(field.tune(field.fps,field.dim,!field.frozen),true));
        chime=glyph("预演整点特效，长按预演半点",6,q->target.rehearse(false));
        chime.setOnLongClickListener(q->{target.rehearse(true);return true;});
        reset=glyph("重置视角",2,q->change(field.move(0,0,1),true));
        expand=glyph("专注预览",3,q->{focus=!focus;requestLayout();expandLabel();});
        back=glyph("上一款",4,q->pick(Native.step(field.style,-1)));
        next=glyph("下一款",5,q->pick(Native.step(field.style,1)));
        apply=button("应用壁纸…",q->target.choose());
        apply.setBackground(shape(0xff326cb2,22,0x64b4dfff));apply.setTextSize(15);
        vertical=add(new ScrollView(c));vertical.setVerticalScrollBarEnabled(false);
        horizontal=add(new HorizontalScrollView(c));horizontal.setHorizontalScrollBarEnabled(false);
        stack=new LinearLayout(c);stack.setOrientation(LinearLayout.VERTICAL);vertical.addView(stack);
        row=new LinearLayout(c);row.setOrientation(LinearLayout.HORIZONTAL);horizontal.addView(row);
        for(int i=0;i<images.length;i++){
            int id=getResources().getIdentifier(Native.info(i,0),"drawable",getResources().getResourcePackageName(R.drawable.taiji));
            images[i]=BitmapFactory.decodeResource(getResources(),id);
        }
        welcome=add(new Welcome(c));welcome.setVisibility(GONE);
        wireGestures();rebuild();refresh();skyFrame.run();
    }
    final class Cover extends FrameLayout {
        final int index;
        final boolean side;
        final TextView label;
        Cover(int k,boolean left){
            super(Glass.this.getContext());index=k;side=left;
            ImageView picture=new ImageView(getContext()){
                final Path corners=new Path();
                @Override protected void onSizeChanged(int w,int h,int pw,int ph){
                    super.onSizeChanged(w,h,pw,ph);corners.reset();
                    corners.addRoundRect(0,0,w,h,dp(10),dp(10),Path.Direction.CW);
                }
                @Override protected void onDraw(Canvas c){
                    int save=c.save();c.clipPath(corners);super.onDraw(c);c.restoreToCount(save);
                }
            };
            picture.setImageBitmap(images[k]);picture.setScaleType(ImageView.ScaleType.CENTER_CROP);
            picture.setBackground(shape(0xff080b18,10,0));picture.setClipToOutline(true);
            FrameLayout.LayoutParams a=new FrameLayout.LayoutParams(dp(left?46:72),dp(left?46:59),Gravity.TOP|Gravity.START);
            a.leftMargin=dp(left?8:6);a.topMargin=dp(left?8:6);addView(picture,a);
            label=text(Native.info(k,1),14,WHITE,true);
            FrameLayout.LayoutParams b=new FrameLayout.LayoutParams(left?dp(74):LayoutParams.MATCH_PARENT,dp(25));
            b.leftMargin=dp(left?64:0);b.topMargin=dp(left?9:67);
            if(!left)label.setGravity(Gravity.CENTER);
            addView(label,b);
            if(left){
                TextView en=text(Native.info(k,2),11,MUTED,false);
                FrameLayout.LayoutParams p=new FrameLayout.LayoutParams(dp(94),dp(21));
                p.leftMargin=dp(64);p.topMargin=dp(32);addView(en,p);
            }
            setContentDescription(Native.info(k,1)+" · "+Native.info(k,2));setFocusable(true);setOnClickListener(q->pick(k));
        }
        void update(){
            boolean selected=field.style==index;setSelected(selected);
            setBackground(shape(selected?0x3cafd5ff:side?0x00000000:0x43212e44,14,selected?0x7bc0e5ff:0));
            label.setTextColor(selected?0xffcae7ff:WHITE);
        }
    }
    void rebuild(){
        stack.removeAllViews();row.removeAllViews();
        int k;for(int j=0;(k=Native.item(tab,j))>=0;j++){
            LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(dp(84),dp(98));p.rightMargin=dp(7);
            row.addView(new Cover(k,false),p);
            LinearLayout.LayoutParams s=new LinearLayout.LayoutParams(LayoutParams.MATCH_PARENT,dp(62));s.bottomMargin=dp(4);
            stack.addView(new Cover(k,true),s);
        }
        count.setText(row.getChildCount()+" 款");
        horizontal.scrollTo(0,0);vertical.scrollTo(0,0);
    }
    void group(int g){
        if(tab==g)return;
        tab=g;rebuild();refresh();requestLayout();
    }
    void pick(int index){
        if(index<0||index>=Native.COUNT)return;
        int g=index<Native.SPACE?0:1;
        if(g!=tab){tab=g;rebuild();}
        impulse=Field.clock();change(field.pick(index,settings),true);
        post(this::reveal);
    }
    void reveal(){
        if((field.style<Native.SPACE)!=(tab==0))return;
        int i=tab==0?(field.style+1)%Native.SPACE:field.style-Native.SPACE;
        if(wide)vertical.smoothScrollTo(0,Math.max(0,dp(i*66+31)-vertical.getHeight()/2));
        else horizontal.smoothScrollTo(Math.max(0,dp(i*91+42)-horizontal.getWidth()/2),0);
    }
    void change(Field nextState,boolean commit){
        field=nextState;target.update(field);
        if(commit){field.save(settings);refresh();animateSky(running);}
    }
    void expandLabel(){expand.setContentDescription(focus?"退出专注预览":"专注预览");expand.invalidate();}
    void refresh(){
        int k=field.style;
        name.setText(Native.info(k,1));english.setText(Native.info(k,2));english.setTextColor(Color.parseColor(Native.info(k,4)));
        hint.setText(Native.info(k,3));
        stats.setText(k<=13?"AetherLang   ·   8 比特 QFT":"AetherLang   ·   14 比特");
        rate.setText(field.fps+" fps");rate.setContentDescription("当前 "+field.fps+" 帧，点击切换帧率");
        moon.setContentDescription(field.dim?"恢复亮度":"低亮度");moon.invalidate();
        motion.setContentDescription(field.frozen?"继续动画":"定格");motion.invalidate();
        groupA.setSelected(tab==0);groupB.setSelected(tab==1);
        groupA.setBackground(shape(tab==0?0xff386da9:0,11,0));groupB.setBackground(shape(tab==1?0xff386da9:0,11,0));
        for(LinearLayout set:new LinearLayout[]{stack,row})for(int j=0;j<set.getChildCount();j++)((Cover)set.getChildAt(j)).update();
        surface.setContentDescription("实时预览 "+Native.info(k,1)+(k<Native.SPACE?"，拖动旋转，双指缩放，双击复位":""));
        requestLayout();
    }
    void wireGestures(){
        ScaleGestureDetector scale=new ScaleGestureDetector(getContext(),new ScaleGestureDetector.SimpleOnScaleGestureListener(){
            @Override public boolean onScale(ScaleGestureDetector s){
                if(field.style>=Native.SPACE)return false;
                change(field.move(field.yaw,field.pitch,field.zoom*s.getScaleFactor()),false);return true;
            }
        });
        GestureDetector pan=new GestureDetector(getContext(),new GestureDetector.SimpleOnGestureListener(){
            @Override public boolean onDown(MotionEvent e){return true;}
            @Override public boolean onDoubleTap(MotionEvent e){
                if(field.style<Native.SPACE)change(field.move(0,0,1),true);return true;
            }
            @Override public boolean onScroll(MotionEvent first,MotionEvent last,float dx,float dy){
                if(field.style>=Native.SPACE||scale.isInProgress()||last.getPointerCount()!=1)return false;
                change(field.move(field.yaw-dx*.011f/d,field.pitch-dy*.011f/d,field.zoom),false);return true;
            }
        });
        surface.setOnTouchListener((v,e)->{
            scale.onTouchEvent(e);pan.onTouchEvent(e);
            if((e.getActionMasked()==MotionEvent.ACTION_UP||e.getActionMasked()==MotionEvent.ACTION_CANCEL)&&field.style<Native.SPACE)field.save(settings);
            return true;
        });
    }
    private final Runnable skyFrame=new Runnable(){
        public void run(){
            double now=Field.clock();
            if(Native.sky(sky,264,420,(now-birth)%90000,Math.exp(-1.8*(now-impulse)))){
                light.setPixels(sky,0,264,0,0,264,420);invalidate();
            }
            if(running&&!field.frozen)postDelayed(this,175);
        }
    };
    void animateSky(boolean on){
        running=on;removeCallbacks(skyFrame);
        if(on)skyFrame.run();else end();
    }
    @Override protected void onDraw(Canvas c){
        c.drawBitmap(light,null,new Rect(0,0,getWidth(),getHeight()),brush);
    }
    private void put(View v,float x,float y,float w,float h){
        int sx=getPaddingLeft(),sy=getPaddingTop();Rect box=new Rect(sx+dp(x),sy+dp(y),sx+dp(x+w),sy+dp(y+h));
        slots.put(v,box);v.measure(MeasureSpec.makeMeasureSpec(Math.max(1,box.width()),MeasureSpec.EXACTLY),MeasureSpec.makeMeasureSpec(Math.max(1,box.height()),MeasureSpec.EXACTLY));
    }
    @Override protected void onMeasure(int wSpec,int hSpec){
        int W=MeasureSpec.getSize(wSpec),H=MeasureSpec.getSize(hSpec);setMeasuredDimension(W,H);
        int pixelW=Math.max(1,W-getPaddingLeft()-getPaddingRight()),pixelH=Math.max(1,H-getPaddingTop()-getPaddingBottom());
        float density=getResources().getDisplayMetrics().density;
        d=Math.min(density,Math.max(density*.72f,Math.min(pixelW/315f,pixelH/330f)));
        float w=pixelW/d,h=pixelH/d;
        boolean large=w>=600||(w>=490&&w>h);
        if(wide!=large){wide=large;post(this::reveal);}
        slots.clear();
        if(focus){
            put(surface,0,0,w,h);
            put(expand,w-54,5,48,48);
        }else{
            boolean shallow=h<501;
            float pad=14,head=shallow?51:64,base=h-67;
            put(logo,pad,shallow?6:10,39,39);put(brand,pad+47,shallow?4:7,w-215,44);
            if(field.style<Native.SPACE&&!field.frozen)put(chime,w-154,shallow?2:6,44,44);
            put(moon,w-106,shallow?2:6,44,44);put(motion,w-57,shallow?2:6,44,44);
            float left=wide?Math.min(226,w*.30f):0;
            float x=wide?left+26:pad,y=head,cw=w-x-pad,foot=wide?base-13:h-(shallow?217:244);
            float bottom=shallow?42:53;
            float titleHeight=shallow?42:80;
            if(!wide&&h<555){foot=h-223;titleHeight=42;bottom=38;}
            if(!wide&&h<451){foot=h-193;titleHeight=41;bottom=34;}
            put(frame,x,y,cw,foot-y);
            put(name,x+17,y+8,46,31);
            put(english,x+64,y+9,cw-167,30);
            if(!shallow&&titleHeight>43)put(hint,x+17,y+38,cw-34,40);
            if(field.style<Native.SPACE)put(reset,x+cw-95,y,44,44);
            put(expand,x+cw-50,y,44,44);
            put(surface,x+1,y+titleHeight,cw-2,Math.max(36,foot-y-titleHeight-bottom));
            if(!wide&&h<420){
                put(surface,x+1,y+42,cw-2,Math.max(36,foot-y-52));
            }else{
            put(stats,x+15,foot-bottom,cw-123,bottom);
            put(bar,x+cw-106,foot-bottom/2-19,92,38);
            put(back,x+cw-105,foot-bottom/2-21,44,42);
            put(next,x+cw-60,foot-bottom/2-21,44,42);
            }
            float tx,ty,tw;
            if(wide){
                put(sidebar,pad,head,left,h-head-14);
                tx=pad+10;ty=head+12;tw=left-20;
                put(section,pad+15,ty+45,75,28);put(count,pad+left-91,ty+45,76,28);
                put(vertical,pad+8,ty+76,left-16,h-ty-150);
                put(rate,pad+12,h-66,left-24,39);
            }else{
                tx=pad;ty=foot+11;tw=Math.min(185,w*.53f);
                put(rate,w-pad-82,ty,82,39);
                if(h<451){
                    put(horizontal,pad,ty+44,w-2*pad,66);
                    put(rate,w-pad-82,ty,82,38);
                }else put(horizontal,pad,ty+46,w-2*pad,98);
            }
            put(tabs,tx,ty,tw,39);
            put(groupA,tx+3,ty+3,tw/2-3,33);
            put(groupB,tx+tw/2,ty+3,tw/2-3,33);
            put(apply,x,base,cw,50);
        }
        if(welcome.getVisibility()==VISIBLE){
            welcome.measure(MeasureSpec.makeMeasureSpec(W,MeasureSpec.EXACTLY),MeasureSpec.makeMeasureSpec(H,MeasureSpec.EXACTLY));
            slots.put(welcome,new Rect(0,0,W,H));
        }
    }
    @Override protected void onLayout(boolean changed,int left,int top,int right,int bottom){
        for(int i=0;i<getChildCount();i++){
            View v=getChildAt(i);Rect r=slots.get(v);
            if(r==null){if(v!=welcome)v.setVisibility(INVISIBLE);continue;}
            v.setVisibility(VISIBLE);v.layout(r.left,r.top,r.right,r.bottom);
        }
    }
    void open(boolean replay){welcome.begin(replay);}
    void end(){welcome.end();}
    final class Welcome extends View {
        long launch;
        final float[] opacity=new float[3];
        final Paint splashBrush=new Paint(Paint.ANTI_ALIAS_FLAG|Paint.FILTER_BITMAP_FLAG);
        Bitmap art;
        Welcome(Context c){super(c);setClickable(true);setOnClickListener(v->end());setContentDescription("Aether Veil，点按跳过");}
        void begin(boolean replay){
            end();int n=Math.min(690,Math.max(256,Math.min(Glass.this.getWidth(),Glass.this.getHeight())));
            art=Bitmap.createBitmap(n,n,Bitmap.Config.ARGB_8888);
            launch=Native.onset(Field.clock(),replay||ValueAnimator.areAnimatorsEnabled());
            if(launch==0){end();return;}
            setVisibility(VISIBLE);requestLayout();invalidate();
        }
        void end(){
            if(launch!=0){Native.dismiss(launch);launch=0;}
            setVisibility(GONE);art=null;
        }
        @Override protected void onDraw(Canvas c){
            if(launch==0)return;
            int code=Native.advance(launch,art,Field.clock(),opacity);
            if(code==2||code<0){post(this::end);return;}
            c.drawColor(Color.argb((int)(236*(1-opacity[2])),9,15,30));
            int size=Math.min(getWidth(),getHeight()),x=(getWidth()-size)/2,y=(getHeight()-size)/2;
            splashBrush.setAlpha((int)(opacity[0]*255));c.drawBitmap(art,null,new Rect(x,y,x+size,y+size),splashBrush);
            splashBrush.setColor(Color.WHITE);splashBrush.setAlpha((int)(255*opacity[0]*opacity[1]));splashBrush.setTextAlign(Paint.Align.CENTER);
            splashBrush.setTextSize(dp(21));splashBrush.setTypeface(Typeface.DEFAULT_BOLD);
            c.drawText("Aether Veil",getWidth()*.5f,y+.692f*size,splashBrush);
            splashBrush.setTypeface(Typeface.DEFAULT);splashBrush.setTextSize(dp(11));
            c.drawText("powered by AetherLang",getWidth()*.5f,y+.753f*size,splashBrush);
            postInvalidateDelayed(20);
        }
    }
}
