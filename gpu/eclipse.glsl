// Cool equatorial ice, copper coronal loops and an occulting sphere.
Dot art_eclipse(uint id,vec4 h,vec4 r,FIELD f) {
    vec2 precession=turn(f,0);
    vec2 stream=turn(f,4);
    float u=h.x,a=u*TAU,z=h.y;
    float bandwidth=spectrum(f,int(h.z*31.));
    vec3 p,c;
    float gain,w;
    float flare=0.;
    vec3 fire=vec3(1.,.193,.028);
    vec3 sun=vec3(1.,.64,.32);
    vec3 ice=vec3(.155,.40,1.);
    if(r.w<.43){
        float dist=.474+(.0019+.053*pow4(z))*h.w;
        float phi=a+.045*sin(a*22.)+.06*wave(a*7.,turn(f,1));
        vec2 radial=cis(a);
        float sector=pow8(ss(.5+.5*wave(phi*3.+.25,precession)));
        float spot=pulse(phi+.32,turn(f,1));
        dist+=.07*sector*pow4(r.x)*z;
        if(r.w<.087){
            float loop=floor(h.z*79.);
            float b=loop*TAU/79.;
            float angle=z*PI;
            float prominence=.009+.174*pow4(hash1(int(loop)))*(.7+.33*wave(2.*b,turn(f,3)));
            a=b+prominence*(cos(angle)+.14*sin(3.*angle)+.59*sin(angle))+.006*h.x;
            dist=.474+prominence*sin(angle)*(1.+.19*wave(5.*angle,turn(f,5)));
            radial=cis(a);
        }
        p=vec3(radial*dist,(r.y-.5)*.17);
        c=mix(sun,fire,ss((dist-.473)*43.));
        c=mix(c,vec3(.44,.60,1.),.54*pow4(ss(.48-.52*radial.y)));
        gain=(.021+.113*sector+.21*spot+.035*pow4(r.z))*(.55+.45*wave(phi*2.+.7,turn(f,0)));
        gain+=.023+.09*pow8(1.-z);
        if(r.w<.087)gain*=.61;
        w=2.26+1.45*pow4(r.y);
        // The limb of a sphere faces the eye for any viewing direction.
        p=ry(rx(p,-f.view.y),-f.view.x);
        if(r.x>.9991&&spot>.5){flare=.68;gain+=.49;w=5.;}
    }else{
        float j=floor(h.z*320.);
        float rnd=hash1(int(j));
        float fine=fract(h.z*320.);
        float band=r.w<.73?0.:(r.w<.904?1.:2.);
        float dist=.579+.417*rnd+.031*cos(28.*rnd)+.014*wave(5.*rnd,stream);
        if(band>.5)dist=.986+(.345+.084*precession.y)*rnd;
        if(band>1.5)dist=1.358+.68*rnd;
        if(band<1.5&&rnd>.52&&rnd<.63)dist+=.073;
        // Differential shear, discrete clumps and waves on circular lanes.
        vec2 arm=turn(f,2);
        vec2 prog=band<.5?turn(f,3):precession;
        float knot=sin(a*3.+rnd*23.+.5*arm.x);
        float arc=pow8(ss(.45+.55*sin(5.*a+18.*rnd+3.*knot)));
        float v=2.*fine-1.;
        float cloud=pow8(h.w);
        dist+=.0018*v+.022*cloud*v+.006*cos(2.*a+rnd*7.+arm.y);
        float y=.018*wave(a*2.+rnd,turn(f,1))+.011*(z-.5)+.056*cloud*(z-.5);
        y+=.018*cos(a-j*.31)*rnd;
        if(band>1.5)y+=.18*sq(rnd)*(z-.5);
        p=vec3(cmul(cis(a),prog)*dist,y).xzy;
        p=rx(p,.262+.05*turn(f,1).x+.014*knot+.032*(dist-1.));
        p=rz(p,.24+.075*precession.y);
        c=mix(sun,fire,ss(rnd+.11*cos(j)));
        if(band>.5)c=mix(ice,vec3(.76,.87,1.),.16+pow4(r.x)*.80);
        if(band>1.5)c=mix(c,vec3(.924,.43,.24),r.y);
        gain=(.029+.138*pow4(r.y)+.14*arc+.042*bandwidth)*(.70+.4*cos(26.*rnd)+.57*pow8(r.z));
        gain*=band>1.5?.93:(band>.5?1.95:1.62);
        w=1.56+.94*pow4(r.x)+1.18*pow8(h.w);
        if(r.y>.99946&&h.w>.35){flare=.8;gain+=.54;w=3.6;}
    }
    Dot d=photon(p,c*gain,w);d.spike=flare;return d;
}
