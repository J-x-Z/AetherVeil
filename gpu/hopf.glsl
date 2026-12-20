// Two strips on the base sphere. Each point lifts to a circle in S³.
// Common phase multiplication preserves the Hopf base; projection is stereographic.
Dot art_hopf(uint id,vec4 h,vec4 r,FIELD f){
    bool silk=id%4u==1u;
    if(silk) {
        uint m=id/4u;
        h.x=fract(float(m/24u)*.61803398875);
        h.y=(floor((float(m%24u)+.5)*5.5)+.5)/132.;
        r.w=.381;
    }
    float a=h.x*TAU;
    float n=floor(132.*h.y);
    float side=n<66.?-1.:1.;
    float j=(n+.5)/66.-(side>0.?1.:0.);
    float u=2.*j-1.;
    float width=fract(132.*h.y)-.5;
    float q=spectrum(f,int(n));
    float stripe=hash1(int(n)+197);
    float fiber=u+.009*width+.015*(stripe-.5);
    vec2 spin=turn(f,0);
    float phase=1.22*fiber+.28*wave(u*4.2+side,turn(f,2));
    float polar=.494+.138*sin(2.92*fiber+2.1*side)+.045*wave(3.32*fiber,turn(f,1))+.081*overtone(f,2).x;
    polar+=.044*(q-.4);
    if(r.w>.879){polar+=.16*(r.y-.5);phase+=.27*(r.x-.5);}
    if(r.w>.953){polar=.195+.21*j;phase=TAU*u;}
    vec2 one=cis(a)*cos(polar);
    vec2 two=cis(a+phase)*sin(polar)*side;
    vec3 p=vec3(one,two.x)*(.48/(1.-two.y));
    p=rx(p,.79+.46*spin.x);
    p=ry(p,.52*spin.y+.25);
    p=rz(p,-.32+.15*turn(f,1).y);
    float lead=pulse(a+u*.61,side>0.?turn(f,3):turn(f,4));
    float tail=pow4(ss(.5+.5*wave(3.*a+u*2.64,turn(f,1))));
    float var1=.42+.48*wave(2.*a+u*1.93,turn(f,2));
    vec3 blue=mix(vec3(.036,.102,.62),vec3(.16,.69,1.),ss(var1+q*.41));
    vec3 red=mix(vec3(.89,.076,.129),vec3(1.,.46,.115),ss(var1+.28*j));
    vec3 c=side>0.?blue:red;
    c=mix(c,vec3(.73,.84,1.),.41*pow4(stripe)+.28*lead);
    float glow=(.022+.056*tail+.143*lead+.04*q)*(.45+.52*r.x+2.4*pow4(stripe));
    glow*=r.w>.953?.39:(r.w>.879?.45:1.);
    float scatter=.0038+.071*pow8(r.z)*(.7+.4*lead);
    if(!silk)p+=sphere(r.xy)*scatter*h.z;
    if(r.w>.953)c=mix(vec3(.25,.28,.69),vec3(.78,.35,.94),j);
    Dot d=photon(p,c*glow,1.94+.83*stripe+1.48*pow8(h.w));
    if(silk){
        d.w=1.67;
        d.c=c*(.085+.18*q+.22*stripe+.58*lead)*(.54+.4*tail);
    }
    if(h.z>.9993&&lead>.16){d.spike=.64;d.c*=1.85;}
    return d;
}
