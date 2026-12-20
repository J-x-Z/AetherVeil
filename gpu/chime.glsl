// SPDX-License-Identifier: MIT
// A moving wave on the material, evaluated in object space before the camera.
// The inactive branch leaves positions, colors and draw counts untouched.
float front(float distanceToWave,float width){
    float x=distanceToWave/width;
    return exp2(-x*x);
}
Dot strike(Dot d,int k,vec4 h,vec4 r,FIELD f){
    float progress=abs(f.tune.w);
    float power=(f.tune.w>0.?1.:.49)*smoothstep(.0,.17,progress)*(1.-smoothstep(.72,1.,progress));
    float t=f.tune.w>0.?progress:1.-progress;
    vec3 p=d.p;
    float radius=length(p.xy);
    float angle=atan(p.y,p.x+.00001);
    float crest=0.;
    vec3 tint=vec3(.81,.67,1.);
    if(k==0){ // a vortex of falling petals opens above the stems
        crest=front(p.y+1.1-2.12*t,.195);
        float top=smoothstep(-.5,.48,p.y);
        p.xz=rot(p.xz,power*top*(.55+.49*crest));
        p.y+=power*top*(.072+.09*crest);
        tint=vec3(1.,.57,.32);
    }else if(k==1){ // an electric pulse runs down the bell and tentacles
        crest=front(p.y-.98+2.14*t,.13);
        p.xz*=1.+power*crest*.23;
        p.y+=.098*power*sin(p.y*4.+6.*t);
        tint=vec3(.31,.76,1.);
    }else if(k==2){ // the eclipse stays occulted as two opposed flares race around it
        crest=pow8(pow4(abs(cos(angle-TAU*t))))*front(radius-.52,.36);
        p.xy*=1.+.17*power*crest*smoothstep(.48,.59,radius);
        tint=vec3(1.,.45,.10);
    }else if(k==3){ // shear the Hopf fibres at the equator without cutting a loop
        crest=front(p.y+.90-1.8*t,.18);
        p.xz=rot(p.xz,power*(p.y*.95+.36*crest));
        tint=vec3(.79,.49,1.);
    }else if(k==4){ // a wave packet sweeps the long axis, portrait or landscape
        vec2 axis=cis(mix(1.27,.235,smoothstep(.64,1.46,f.canvas.x/f.canvas.y)));
        float along=dot(axis,p.xy);
        crest=front(along+1.75-3.5*t,.245);
        p.xy+=vec2(-axis.y,axis.x)*power*crest*.135*sin(14.*along-37.*t);
        p.z+=.20*power*crest*cos(9.*along+angle);
        tint=vec3(.28,.62,1.);
    }else if(k==5){ // two circular wavefronts displace the standing wave
        float lengthXZ=length(p.xz);
        crest=front(lengthXZ-1.95*t,.136)+.53*front(lengthXZ+.32-1.95*t,.114);
        p.y+=power*(.172*crest-.074*front(lengthXZ+.17-1.95*t,.138));
        tint=vec3(1.,.55,.17);
    }else if(k==6){ // close and reopen the two wings along the midrib
        crest=front(abs(p.x)-t*1.15,.13);
        float fold=power*(.22+.32*sq(sin(2.*PI*t)));
        float signX=sign(p.x);
        p.xz=rot(p.xz,signX*fold);
        tint=vec3(.84,.44,1.);
    }else if(k==7){ // five-lobed corona on the 3:2:5 knot
        crest=pow8(ss(.5+.5*cos(5.*angle-TAU*t)));
        p.xy*=1.+power*(.158*crest-.034);
        p.z+=power*.125*sin(3.*angle+TAU*t);
        tint=vec3(1.,.69,.33);
    }else if(k==8){ // unwind a spiral from the heart of the rose
        crest=front(radius-1.04*t+.045*sin(5.*angle+TAU*t),.118);
        p.xy=rot(p.xy,power*(.32-.47*radius));
        p.z+=.19*power*crest;
        tint=vec3(.68,.43,1.);
    }else if(k==9){ // follow the split orders away from the grating
        float wide=smoothstep(.64,1.46,f.canvas.x/f.canvas.y);
        vec2 origin=mix(vec2(.0,.38),vec2(-.24,.0),wide);
        crest=front(length(p.xy-origin)-1.83*t,.147);
        tint=mix(vec3(1.,.53,.28),vec3(.42,.73,1.),h.z);
    }else if(k==10){ // a pair of luminous wakes lifts the fin tips
        crest=front(abs(p.x)+.34*p.y-1.27*t,.153);
        p.y+=power*.19*abs(p.x)*sin(6.*abs(p.x)-TAU*t);
        p.z+=.10*power*crest;
        tint=vec3(.17,.73,1.);
    }else if(k==11){ // meet at the equator, then release towards both poles
        crest=front(abs(p.y)-.96*abs(2.*t-1.),.13);
        p.xz=rot(p.xz,power*.95*p.y);
        p.xz*=1.+.156*power*crest;
        tint=mix(vec3(.30,.48,1.),vec3(1.,.40,.21),smoothstep(-.03,.03,p.y));
    }else{ // Taiji: opposing fish, concentric wave and a rotating outer halo
        crest=front(radius-1.02*t,.090)+.43*front(radius+.21-1.02*t,.064);
        p.z+=.067*power*crest;
        tint=mix(vec3(.29,.62,1.),vec3(1.,.63,.19),smoothstep(-.015,.015,d.c.r-d.c.b));
    }
    float hit=power*crest*(.65+.73*spectrum(f,int(31.99*h.z)));
    d.p=p;
    d.w*=1.+.28*hit;
    d.c=d.c*(1.+1.85*hit)+tint*hit*min(.19,1.55*length(d.c));
    if(r.w>.9991&&hit>.19)d.spike=max(d.spike,.68*hit);
    return d;
}
