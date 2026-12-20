// Layered free-edged petals on phyllotactic axes, defined in flower coordinates.
Dot rosace(vec4 h,vec4 r,FIELD f,float code,float solo) {
    float n=floor(27.0*r.z);
    float t=(n+.8)/27.0;
    float o=sqrt(t);
    float a0=n*2.39996323+code*TAU;
    float u=h.y*2.-1.;
    float v=sqrt(h.x);
    float rim=r.w<.20 ? 1.:0.;
    if(rim>.5)v=1.-.034*pow4(h.x);
    float zeta=spectrum(f,int(n+code*21.));
    float breath=wave(a0*.24,turn(f,2))*.036+.039*moment(f,2).x;
    float sep=.93+.07*sin(n*13.146)+breath;
    float tip=v*(1.-.20*pow4(u));
    float fold=smoothstep(.67,1.,tip);
    float a=a0+u*(1.02-.37*t+.14*v)+.68*(1.-t)*v+.21*v;
    float edge=.018*sin(u*7.+n)+.011*sin(u*13.+n*2.13)+.006*sin(u*29.+n*.81);
    float rad=(.018+.97*t)*(.21+.79*pow(tip,1.47))*(1.-.28*u*u);
    rad+=.05*tip+.102*o*fold*(1.+.44*u)+edge*o*v;
    rad+=.032*u*o+.15*o*sin(v*PI)*(.48-u*u);
    float z=mix(-.35,.83-.64*o*o+.076*cos(n*3.41),sin(tip*1.69));
    z+=.08*u+.087*u*u-.16*o*fold+.045*sin(u*4.+a0)*o*v+edge*v-.055*zeta;
    vec3 p=vec3(cis(a)*rad*sep,z+breath*tip);
    float loosen=pow8(pow4(r.y));
    p+=sphere(r.xw)*(.009*h.w+.115*loosen)*(.7+.38*turn(f,1).y);
    float edgeLight=pow8(tip)+rim*.43;
    float nerve=pow8(.5+.5*cos(76.*u+3.*sin(v*2.+n+.25*u)));
    float speckle=.14+.78*pow4(h.z)+2.0*pow8(pow8(h.z));
    float lightness=(.034+.40*edgeLight+.055*nerve)*speckle;
    lightness*=.53+.92*ss(.48+p.y*.35-p.x*.32+z*.52)+.19*zeta;
    lightness*=.78+.47*pulse(a+u*.58+code*TAU,turn(f,4));
    float bias=ss(.48+.34*cos(code*22.7)+.37*p.y);
    vec3 petal=mix(vec3(.76,.024,.122),vec3(1.,.211,.26),bias);
    vec3 rimcol=mix(vec3(1.,.163,.255),vec3(1.,.52,.34),bias);
    if(solo>.5){
        petal=mix(vec3(.085,.124,.82),vec3(.49,.12,.85),ss(.46-.5*p.x+o*.22));
        rimcol=mix(vec3(.31,.52,1.),vec3(1.,.25,.42),ss(.42+.54*sin(a0*.45)+.2*p.x));
        lightness*=1.28;
    }
    vec3 c=mix(petal,rimcol,ss(.12+.52*rim+.28*edgeLight));
    c=mix(c,vec3(1.,.84,.79),pow8(pow8(h.z))*.85);
    Dot d=photon(p,c*lightness,(1.98+1.06*h.w+pow8(h.z)*1.4)*mix(.89,1.19,solo));
    if(h.z>.99931&&v>.8)d.spike=.83;
    return d;
}
Dot art_roses(uint id,vec4 h,vec4 r,FIELD f) {
    float n=floor(h.w*14.);
    float k=fract(h.w*14.);
    float a=n<1.?0.:(n<6.?(n-1.)*TAU/5.:(n-6.)*TAU/8.+.38);
    float rad=n<1.?0.:(n<6.?.368:.558);
    float y=n<1.?.493:(n<6.?.312:.040);
    float b=n<1.?.11:(n<6.?.68:1.20);
    float size=n<1.?.385:(n<6.?.328:.277);
    y+=.041*sin(n*9.431);
    vec3 center=vec3(sin(a)*rad,y,cos(a)*rad);
    vec2 orbit=turn(f,0);
    b+=.092*sin(n*3.44)+.06*turn(f,1).x;
    Dot d;
    if(k<.73){
        d=rosace(vec4(h.xyz,k/.73),r,f,n/13.,0.);
        d.p=center+ry(rx(rz(d.p,n*1.75),b-1.571),-a)*size;
        float facing=cmul(center.xz,orbit).y;
        d.c*=mix(.36,1.40,smoothstep(-.28,.52,facing+.38*center.y))*(.95+.25*cos(n*3.86));
        d.c*=mix(vec3(1.,.72,.77),vec3(.96,1.47,1.50),.5+.5*sin(n*2.347));
        d.c*=1.98;d.w*=1.15;
        // Hairline phosphor, brightest on the folds facing the viewer.
        d.c*=.66+.74*smoothstep(-.12,.155,cmul(d.p.xz-center.xz,orbit).y+.48*(d.p.y-center.y));
    }else if(k<.835){
        // Luminous sepals and sprays of pale gypsophila.
        float j=floor(h.y*23.);
        float v=h.x;
        float side=(fract(h.y*23.)-.5);
        float phi=j*TAU/23.;
        float w=sin(PI*v);
        vec3 p=vec3(.08+.627*v+.067*cos(j*17.),-.413+.48*v+.22*cos(j*3.32)*v,.0);
        p.x+=.083*sin(v*PI*1.59);
        p.z+=.24*w*side+.036*cos(j+v*PI);
        p.y+=.069*w*abs(side)*2.;
        p*=vec3(1.03,.84,1.);
        p.xz=rot(p.xz,phi+v*.28);
        float e=1.-abs(side)*2.;
        float glow=.085+.25*pow8(e)+.29*pow8(1.-e);
        vec3 color=mix(vec3(.35,.28,.52),vec3(.86,.62,.47),v);
        if(r.x>.65){
            float bud=floor(v*8.);
            float theta=bud*2.4+j;
            p.y+=.085+.16*hash1(int(j))+.024*sin(31.*v);
            p.xz+=cis(theta)*(.035*v);
            p+=sphere(r.zw)*(.042*r.y+.052*v);
            color=vec3(.96,.68,.456);
            glow=(.21+1.1*pow4(r.y))*(.37+v);
        }
        d=photon(p,color*glow,2.6+1.86*pow4(h.z));
    }else if(k<.911){
        float v=h.x;
        float s=(v-.295)/.705;
        vec3 p=mix(vec3(.0,-.446,.0),center,s);
        p.xz+=cis(a+.38)*(.054+.019*cos(n));
        p.xz+=cis(h.y*TAU)*(.015+.011*v);
        p.y-=.09*(1.-v)*hash1(int(n));
        vec3 c=mix(vec3(.76,.255,.126),vec3(.58,.23,.42),v);
        d=photon(p,c*(.115+.39*pow4(h.z))*(1.-.59*v),2.33);
    }else{
        float s=h.y<.5?-1.:1.;
        float u=fract(h.y*2.)-.5;
        float v=h.x;
        vec3 p;
        if(r.z<.45){
            float phi=TAU*v;
            p=vec3(s*.157*(1.-cos(phi)),.093*sin(phi)+s*.046*sin(PI*v),.058*sin(phi)*s);
            p.yz+=rot(vec2(.124*u,0.),phi*1.5);
        }else if(r.z<.82){
            p=vec3(s*v*(.29+.13*sin(PI*v)),-.42*v+.058*sin(TAU*v)+s*.08*v,.10*sin(PI*v));
            p.xy+=rot(vec2(u*.094,.0),sin(v*4.)*1.9);
            p.x+=s*.052*turn(f,3).y*v;
            p.z+=v*.058*turn(f,2).x;
        }else p=vec3(.11*cos(TAU*v),.081*u,.11*sin(TAU*v)-.06);
        p+=vec3(.0,-.42,.083);
        float e=pow8(2.*abs(u));
        vec3 c=mix(vec3(.96,.42,.27),vec3(1.,.82,.65),e);
        d=photon(p,c*(.049+.28*e+.085*pow4(h.z)),2.1+1.2*r.x);
    }
    d.p.xz=cmul(d.p.xz,orbit);
    d.p=rz(rx(d.p,.33+.12*turn(f,2).x),-.085+.045*turn(f,1).x);
    return d;
}
