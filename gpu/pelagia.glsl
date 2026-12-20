// Umbrella, radial canals, rim, oral arms and marginal tentacles.
Dot art_pelagia(uint id,vec4 h,vec4 r,FIELD f){
    float group=r.w<.795?0.:(r.w<.918?1.:2.);
    float g=group*1.95;
    float u=h.x, a=TAU*h.y;
    float choice=r.z;
    vec2 beat=cmul(turn(f,6),cis(g));
    vec2 drift=turn(f,2);
    float flex=wave(.2,beat);
    float bell=.491+.041*flex;
    float ht=.37-.035*flex;
    float tint=.5+.5*cos(a*4.+.8);
    vec3 ice=vec3(.32,.71,1.);
    vec3 uv=vec3(.132,.129,.97);
    vec3 coral=vec3(.97,.188,.42);
    vec3 p,c;float gain=1.;float w=2.24;
    float rim=.0;
    if(choice<.495){
        float phi=1.826*sqrt(u);
        if(choice<.077){phi=1.832-.044*pow4(u);rim=1.;}
        if(choice>.413){a=TAU*(floor(32.*h.y)+(.5-r.x)*.128)/32.;}
        float rad=sin(phi)*bell;
        float scallop=cos(a*16.);
        rad*=1.-(.018+.026*phi)*(.42-.58*scallop)*sin(phi);
        rad*=1.+.025*wave(3.*a,drift);
        float y=ht*(cos(phi)+.25);
        y+=pow4(phi/1.84)*(.027*scallop+.013*cos(a*48.)+.024*wave(4.*a,turn(f,3)));
        p=vec3(rad*cos(a),y,rad*sin(a));
        float freckle=pow8(.5+.5*sin(a*24.+cos(phi*21.)))*pow4(.5+.5*cos(46.*phi+a*3.));
        float crossfade=ss(.36+.46*cos(2.81*phi+a)+.18*turn(f,2).y);
        c=mix(uv,ice,.24+.35*crossfade+.24*rim);
        c=mix(c,coral,.6*pow4(tint)*(.36+.64*rim));
        gain=(.050+.22*rim+.14*pow8(.5+.5*scallop)+.50*freckle)*(choice>.413?1.13:1.);
        gain*=.55+.60*sin(phi)+.31*wave(6.*phi,beat);
        gain+=.1*pow8(.5+.5*cos(phi*7.+a*2.));
        p+=sphere(vec2(h.w,r.y))*.015*pow4(h.z);
        w=2.4+.93*rim;
    }else if(choice<.614){
        // Four curved luminous horseshoes below the bell.
        float side=floor(4.*h.y);
        float az=side*1.571+.22;
        float phi=-2.74+5.48*u;
        float radius=.098+(fract(h.y*4.)-.5)*(.039+.019*sin(phi*5.));
        p=vec3(.145+radius*cos(phi),.188+.055*cos(phi)+.03*sin(phi*3.)+.022*flex,.77*radius*sin(phi));
        p.xz=rot(p.xz,az);
        p+=sphere(vec2(h.w,h.z))*r.x*.028;
        c=mix(coral,ice,.34+.32*sin(2.*phi));gain=.094+.056*cos(3.*phi);
    }else if(choice<.792){
        float branch=floor(h.y*5.);
        float phase=branch*TAU/5.;
        float v=fract(h.y*5.)-.5;
        float b=phase+u*5.3+.57*wave(u*4.-g,turn(f,4));
        float r0=.108+.126*sin(PI*u)+.022*cos(12.*u+phase);
        float range=.152*(.24+.76*sin(PI*pow(u,.8)));
        float twist=25.*u+.86*sin(43.*u)+b;
        float y=.199-u*(.934+.128*cos(phase))+.053*v*sin(twist);
        p=vec3(cis(b)*(r0+range*v*cos(twist)),y).xzy;
        p.xz+=cis(b+1.57)*v*range;
        p.xz+=u*u*vec2(.238*wave(3.*u+g,drift),.147*sin(u*5.));
        c=mix(uv,coral,.6+.32*sin(phase+u*8.));
        c=mix(c,ice,ss(2.*abs(v))*.78);
        gain=(.155+.45*pow4(2.*v))*(1.-.60*u);
    }else{
        float j=floor(h.y*72.);
        float phi=j*TAU/72.;
        float z1=hash1(int(j)+3);
        float v=u*(.41+.88*z1);
        float q=spectrum(f,int(j));
        float rad=bell*.95*(1.+.021*cos(phi*16.));
        float trail=phi+v*(.035+.25*z1);
        p=vec3(cis(trail)*(rad*(1.-.34*v)+v*.078*sin(phi*7.)),-v).xzy;
        p.y+=.025*cos(phi*16.)+.021*wave(4.*phi,turn(f,3));
        p.x+=v*(.30*wave(2.68*v+g,drift)+.037*wave(v*10.+phi,turn(f,4)));
        p.z+=v*.16*wave(v*3.3+phi,turn(f,2));
        p.xz+=cis(phi)*v*.014*sin(19.*v+phi+2.*drift.x);
        p+=sphere(vec2(h.z,h.w))*(.0012+.006*v*pow4(r.y));
        c=mix(ice,mix(uv,coral,q),.26+.58*ss(u+.42*sin(phi)));
        gain=(.10+.15*z1+.15*q+1.7*pulse(13.*v+phi,turn(f,7)))*(1.-u*u);
        w=1.45+z1*.78;
    }
    p.y+=.278+.024*flex;
    p.xz=cmul(p.xz,turn(f,0));
    p=rz(rx(p,-.20+.18*drift.x),-.33+.13*drift.y);
    p.y+=.047*turn(f,1).x;
    if(group>.5){
        float aspect=f.canvas.x/f.canvas.y;
        float wide=smoothstep(.65,1.52,aspect);
        p*=group<1.5?.48:.34;
        p=rz(p,group<1.5?.68:-.13);
        p+=group<1.5?vec3(-.686-.51*wide,1.02-1.39*wide,-.82):vec3(.73+.55*wide,-1.13+1.55*wide,-1.25);
        p.xy+=.124*cmul(cis(g),drift);
        gain*=group<1.5?.72:.61;
        w*=.98;
    }else {p.x+=.06*turn(f,1).x;}
    float spark=.39+.56*pow4(h.z)+1.32*pow8(r.x);
    Dot d=photon(p,c*gain*spark,w+.73*pow4(r.x));
    if(h.z>.9992&&r.y>.76)d.spike=.5;
    return d;
}
