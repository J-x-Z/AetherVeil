// The dust shares the camera and phase register with the primary geometry.
Dot dust(uint id,vec4 h,vec4 r,FIELD f,int k) {
    vec3 p=(vec3(h.xyz)-.5)*vec3(5.3,3.1,4.1);
    p.xy+=.135*cmul(cis(6.28*r.w),turn(f,1))+.046*cmul(cis(6.28*r.z),turn(f,2));
    float star=pow8(pow8(r.x));
    float b=.008+.05*pow4(h.w)+star*.43;
    vec3 c=mix(sky(k),dusk(k),r.y);
    c=mix(c,vec3(.9,.84,1.0),.24+star*.44);
    b*=.50+.50*sq(wave(r.z*TAU,turn(f,3)));
    if(k==2)b*=1.28;
    if(k==1){p.y+=.35*turn(f,0).y;b*=.62;}
    if(k==5)b*=.35;
    Dot d=photon(p,c*b,(1.25+1.40*r.x+star*2.2)*(.76+.29*h.w));
    if(r.x>.9988&&r.y>.32)d.spike=.85;
    return d;
}
struct Projected {vec4 pos;vec4 color;float size;};
Projected project(uint id,FIELD f) {
    int k=int(f.canvas.z+.5);
    uint seed=avalanche(id+uint(k)*36283u+1u);
    vec4 h=vec4(hf(seed+1u),hf(seed+2u),hf(seed+3u),hf(seed+4u));
    vec4 r=vec4(hf(seed+5u),hf(seed+6u),hf(seed+7u),hf(seed+8u));
    Dot d;
    if(id%53u==0u)d=dust(id,h,r,f,k);
    /*ROUTE*/
    else d=photon(vec3(0.0),vec3(0.0),1.0);
    if(f.tune.w!=0.&&k<13&&id%53u!=0u)d=strike(d,k,h,r,f);
    vec2 size=f.canvas.xy;
    float a=size.x/size.y;
    vec3 p=k>=13?vec3(d.p.xy,0.):rx(ry(d.p,f.view.x),f.view.y);
    float scale=mix(f.tune.z,1.0,smoothstep(.57,1.52,a));
    float fit=scale*min(size.y,size.x)*f.view.z;
    float persp=4.45/max(1.6,4.45-p.z);
    vec2 clip=p.xy*persp*fit/size;
    float focus=k==0?.23:(k==8?.14:.06);
    float blur=max(0.0,abs(p.z-focus)-(k==12?.48:.26));
    float aperture=(k==5?1.45:(k==8?3.8:2.62));
    float px=min(5.0,max(.01,fit/1080.0));
    float diameter=d.w*px*persp;
    float radius=aperture*blur*blur*px*persp;
    float w=clamp(sqrt(sq(diameter)+sq(radius)),1.85,70.0);
    float energy=sq(diameter/w)*f.tune.x;
    float depth=clamp(.83+p.z*.49,.24,1.6);
    // Hide dust and the rear half of the ring behind a real 3D sphere.
    if(k==2) {
        vec3 eye=vec3(0.,0.,4.45);
        vec3 ray=normalize(p-eye);
        float b=dot(ray,-eye);
        float impact=length(eye+b*ray);
        if(length(p-eye)>b)energy*=smoothstep(.469,.473,impact);
    }
    if(d.spike>0.0){w=clamp(7.0*w,7.0,118.0);energy*=1.1;}
    Projected o;
    o.pos=vec4(clip,0.5-.12*p.z,1.);
    o.color=vec4(max(vec3(.0),d.c)*energy*depth,d.spike);
    o.size=w;return o;
}
vec4 light(vec2 coord,vec4 c) {
    vec2 p=coord*2.0-1.0;
    float rr=dot(p,p);
    float glow=exp2(-6.25*rr)*ss((1.-rr)*3.6);
    if(c.w>0.) {
        vec2 q=abs(p);
        float lens=exp2(-140.*min(q.x,q.y)-6.*max(q.x,q.y));
        glow=exp2(-274.0*rr)+.085*exp2(-19.0*rr)+c.w*.34*lens;
    }
    return vec4(c.xyz*glow,0.);
}
