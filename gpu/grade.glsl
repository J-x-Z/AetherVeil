vec3 finishColor(vec2 uv,vec3 lightIn,vec3 halo,FIELD f){
    int k=int(f.canvas.z+.5);
    vec2 p=(uv-.5)*f.canvas.xy/min(f.canvas.x,f.canvas.y);
    float v=ss(1.0-.71*dot(uv-.5,uv-.5));
    vec3 wash=sky(k)*exp2(-6.0*dot(p-vec2(-.16,.14),p-vec2(-.16,.14)))+
        dusk(k)*exp2(-4.0*dot(p+vec2(-.23,.20),p+vec2(-.23,.20)));
    vec3 base=vec3(.009,.011,.024)+.049*wash;
    if(k==1)base+=vec3(.012,.045,.084)*smoothstep(.03,.86,uv.y)*exp2(-5.*p.x*p.x);
    if(k==2) {
        float sc=mix(f.tune.z,1.,smoothstep(.57,1.52,f.canvas.x/f.canvas.y))*f.view.z;
        vec2 pos=2.*p/sc;
        float rr=length(pos);
        base*=.19+.72*smoothstep(.39,.68,rr);
        vec2 sun=rot(turn(f,0),1.75)*.474;
        vec2 b=pos-sun;
        float d=length(b);
        vec3 tint=vec3(1.,.49,.148);
        lightIn+=vec3(1.,.87,.63)*(.4*exp2(-800.*d*d)+4.7*exp2(-9900.*d*d));
        float sp=abs(b.y)*94.+abs(b.x)*3.3;
        vec2 bb=rot(b,1.1);
        float crossLight=exp2(-sp)+.76*exp2(-125.*abs(bb.y)-8.5*abs(bb.x));
        float rim=exp2(-abs(rr-.474)*166.);
        halo+=tint*(.59*crossLight+.29*exp2(-d*10.)+.022*exp2(-d*3.9)+.42*rim*exp2(-d*3.2));
    }
    if(k>=13) {
        float cloud=.5+.5*sin(p.x*9.5+p.y*5.5+1.54*turn(f,0).x+sin(p.y*8.+p.x*6.))+overtone(f,1).y;
        base=vec3(.011,.022,.034)+vec3(.006,.013,.029)*cloud;
        halo*=.29;
    }
    vec3 c=(lightIn+halo)*f.view.w;
    // Soft shoulder with retained hue in bright filaments.
    float l=max(c.x,max(c.y,c.z));
    vec3 tint=c/(l+.00001);
    vec3 em=pow(max(tint,vec3(0.)),vec3(.64));
    em=mix(em,vec3(1.0),.54*smoothstep(1.23,5.5,l));
    em*=pow(l/(.87+l),.64);
    vec3 film=(base+em*.975)*v*(1.-.37*f.canvas.w);
    float grain=fract(52.982*fract(dot(floor(uv*f.canvas.xy),vec2(.06711056,.00583715))));
    return clamp(film+(grain-.5)*(.009+.018*ss(l)),0.,1.);
}
