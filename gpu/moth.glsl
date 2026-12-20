vec2 bez(vec2 a,vec2 b,vec2 c,vec2 d,float t){
    float s=1.-t;return a*(s*s*s)+3.*b*(s*s*t)+3.*c*(s*t*t)+d*(t*t*t);
}
// Single-rail |0>, |1> Wigner density at complex phase-space coordinate uv.
// Z = rho00-rho11; X-iY = 2 rho01. The reduced state need not be pure.
float wigner(vec2 uv,FIELD f,int bit) {
    vec2 zc=moment(f,bit);
    vec2 xy=turn(f,bit)*zc.y;
    float radius=dot(uv,uv);
    return (2./PI)*exp(-2.*radius)*(zc.x+2.*(1.-zc.x)*radius+2.*dot(uv,xy));
}
Dot art_moth(uint id,vec4 h,vec4 r,FIELD f) {
    float side=h.w>.5?1.:-1.;
    float u=h.x,v=sqrt(h.y);
    float flap=.36+.43*turn(f,5).x+.103*moment(f,5).x;
    float charge=spectrum(f,int(28.*u));
    vec2 mid=turn(f,2);
    float tail=0.;
    vec3 pale=vec3(.76,.86,1.);
    vec3 amber=vec3(1.,.368,.134);
    vec3 p,c;
    float gain,w;
    if(r.w<.904){
        bool upper=r.z<.584;
        bool rim=r.w<.115;
        bool vein=r.w>.75;
        if(rim)v=.982+.018*h.y;
        if(vein)u=(floor(u*16.)+.5+.19*(r.y-.5))/16.;
        vec2 tip;
        if(upper) {
            if(u<.37)tip=bez(vec2(.061,.135),vec2(.297,.507),vec2(.695,.627),vec2(.985,.631),u/.37);
            else if(u<.74)tip=bez(vec2(.985,.631),vec2(.844,.447),vec2(.949,.174),vec2(.692,.038),(u-.37)/.37);
            else tip=bez(vec2(.692,.038),vec2(.526,-.059),vec2(.240,-.083),vec2(.056,-.042),(u-.74)/.26);
        }else {
            if(u<.33)tip=bez(vec2(.049,.038),vec2(.286,.014),vec2(.559,.114),vec2(.695,-.063),u/.33);
            else if(u<.78)tip=bez(vec2(.695,-.063),vec2(.762,-.376),vec2(.359,-.421),vec2(.258,-.516),(u-.33)/.45);
            else tip=bez(vec2(.258,-.516),vec2(.109,-.413),vec2(.041,-.249),vec2(.021,-.073),(u-.78)/.22);
            tail=exp2(-sq((u-.635)*31.));
            tip+=vec2(.098,-.35)*tail;
        }
        tip*=1.+.022*sin(32.*u*PI)*(.23+.77*ss((u-.30)*13.));
        vec2 xy=mix(vec2(.014,upper?.052:-.011),tip,v);
        xy.y+=.049*sin(v*3.14)*sin(2.06*u+.4)*(upper?1.:-1.);
        float psi=wave(v*5.32+u*4.,turn(f,4));
        float depth=.132*sin(PI*v)*(.72+.34*sin(8.5*u))+.046*psi*v+.018*cos(u*32.*PI)*v;
        p=vec3(xy,depth+(upper?.027:-.03));
        p.xz=rot(p.xz,flap+v*.143+tail*.25);
        p.x*=side;
        p+=sphere(vec2(r.x,h.z))*.032*pow4(r.y);
        vec2 target=upper?vec2(.679,.33):vec2(.412,-.244);
        vec2 mirror=(xy-target)*(upper?vec2(6.,8.01):vec2(7.89,8.96));
        float field=wigner(mirror,f,upper?3:6);
        float spots=length(mirror);
        float ring=exp2(-330.*sq(spots-.74))+.62*exp2(-360.*sq(spots-.59));
        float cell=.51+.49*cos(u*32.*PI+1.52*sin(8.11*v+u));
        float stria=pow8(cell);
        float scallop=pow8(.5+.5*cos(53.*v+.72*cos(32.*u*PI)+12.*field));
        float line=pow4(.5+.5*cos(23.*field+v*17.+sin(20.*u)+.49*psi));
        float spec=ss(.54+.49*psi+.24*charge);
        vec3 sapphire=mix(vec3(.048,.072,.65),vec3(.062,.48,.96),spec);
        vec3 violet=mix(vec3(.26,.053,.80),vec3(.84,.165,.53),spec);
        c=mix(sapphire,violet,ss(.38-.34*cos(u*6.)-.42*field+.32*line));
        c=mix(c,amber,ss(ring*.85+.64*pow8(v)*scallop+max(-field,0.)*2.6));
        c=mix(c,pale,ss(.34*pow8(v)+.18*stria+.49*ring));
        float glint=.53+.42*h.z+2.6*pow8(h.z);
        gain=(.018+.081*stria+.099*pow8(v)+.066*line+.24*abs(field)+.34*ring)*glint;
        gain*=.47+.48*ss(v*2.)+.29*charge;
        gain+=.26*abs(field)*ss(v*1.42);
        if(vein){c=mix(c,pale,.62);gain*=.83;}
        if(rim)gain*=1.07;
        w=1.923+.82*pow4(h.z);
        if(r.w>.69&&r.w<.75){
            p+=sphere(vec2(h.z,r.x))*(.031+.26*pow4(r.y));
            gain*=.43;w*=1.31;
        }
    }else if(r.w<.971){
        float y=mix(-.343,.165,u);
        float rad=(.012+.018*sin(PI*u)+.011*exp2(-394.*sq(u-.79)))*sqrt(1.-pow4(2.*u-1.));
        p=vec3(cis(h.y*TAU)*rad,y).xzy;
        c=mix(amber,pale,sq(sin(27.*u)));
        gain=(.071+.28*pow8(h.z))*(.68+.46*u);
        w=1.76;
    }else{
        p=vec3(bez(vec2(.014,.129),vec2(.012,.21),vec2(.046,.27),vec2(.129,.36),u),.087*u);
        p.x*=side;
        p.x+=.017*mid.y*u;
        p+=sphere(vec2(r.x,r.y))*(.0023+.014*pow8(u));
        c=mix(pale,amber,u);
        gain=.087+.35*pow8(u);
        w=1.84;
    }
    p=rz(ry(rx(p,-.225+.22*mid.x),.48*turn(f,1).x),-.22+.235*turn(f,0).x);
    p.y+=.066*mid.y;
    p*=.855;
    Dot d=photon(p,c*gain,w);
    if(r.x>.9989&&h.z>.81){d.spike=.67;d.c*=1.79;}
    return d;
}
