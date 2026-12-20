float plate(float x,float y,float m,float n){
    return cos(m*PI*x)*cos(n*PI*y)-cos(n*PI*x)*cos(m*PI*y);
}
Dot art_dunes(uint id,vec4 h,vec4 r,FIELD f) {
    float x=4.58*(h.x-.5),z=3.57*(h.y-.51);
    float sz=f.canvas.x/f.canvas.y;
    bool rail=id%3u==1u;
    if(rail){
        uint j=id/3u;
        x=4.58*(fract(float(j/87u)*.61803398875)-.5);
        z=3.57*((float(j%87u)+.5)/87.-.51);
    }
    vec2 s=turn(f,0);
    vec2 t=turn(f,2);
    float q=spectrum(f,4)+spectrum(f,19);
    vec2 sheet=rot(vec2(x,z),-.21+.12*s.x);
    float a=sheet.x*.71+.04*s.y;
    float b=sheet.y*.71+.19*t.x;
    float n1=plate(a,b,3.,2.);
    float n2=plate(a,b,1.,4.);
    float mixMode=.43+.34*turn(f,1).x+.18*overtone(f,1).y;
    float mode=mix(n1,n2,mixMode);
    float node=exp2(-39.*mode*mode);
    float y=.158*mode+.115*wave(a*4.-b*2.,s)-.067*wave(3.*b,t);
    y+=.053*plate(a,b,6.,5.)*(.17+q);
    float crest=ss(.44+.39*mode+.13*sin(a*8.+b*1.6));
    if(!rail)y+=.036*pow4(r.x)*(.35+crest);
    if(!rail)y+=.145*pow8(pow4(r.w))*node;
    float flight=rail?0.:pow8(pow8(h.w));
    y+=flight*.65*(.51+.46*turn(f,1).y)*(.6+.43*cos(3.*x));
    vec3 p=vec3(x,y-.14,z);
    p=rx(p,.318+.061*s.x);
    if(sz<1.)p.y*=mix(1.55,1.,sz);
    p=rz(p,.052);
    vec3 dark=vec3(.084,.18,.72);
    vec3 gold=vec3(1.,.384,.066);
    vec3 color=mix(dark,vec3(.427,.117,.216),ss(crest-.18));
    color=mix(color,gold,ss(1.61*node+.57*pow4(crest)));
    color=mix(color,vec3(1.,.824,.49),ss(pow8(h.z)*.61+.51*pow4(node)));
    float w=rail?1.84:2.26+1.41*pow4(h.z)+flight;
    float glow=(.086+.142*crest+.56*node+.27*pow8(crest))*(.25+.67*r.y+1.1*pow8(h.z));
    glow*=.89+.43*wave(a*6.+b*2.,turn(f,3));
    glow*=.50+.63*smoothstep(-1.77,-.31,z);
    glow*=1.-smoothstep(1.83,2.29,abs(x));
    glow*=1.-smoothstep(1.65,1.83,abs(z));
    if(rail){glow*=1.04+.7*crest;color=mix(color,vec3(.82,.41,.18),.23);}
    glow*=.85+.63*pulse(a*3.+b*6.,turn(f,4));
    Dot d=photon(p,color*glow,w);
    if(r.z>.9992&&node>.45){d.spike=.83;d.c*=2.;}
    return d;
}
