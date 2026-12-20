// SPDX-License-Identifier: MIT
// Strata. Six cut-paper mountain profiles recede through warm morning fog.
float st_haze(float x) {return 1./(1.+x*x);}
vec3 strata_art(vec2 uv, vec2 size, float pan, vec4 q, vec4 a, vec4 b, vec2 c) {
    float aspect=size.x/size.y;
    vec2 p=(uv-.5)*vec2(aspect,1.);
    p.x+=pan*min(.8,aspect);
    float x=p.x;
    float sx=-aspect*(.055+.065*smoothstep(.6,1.6,aspect))+.038*q.x;
    float sy=-.091+.023*q.z+.013*b.y;
    float r=.058*min(1.,aspect*1.7);
    float sd=length(p-vec2(sx,sy))-r;
    float px=max(1.6/size.y,.00045);
    vec3 cloud=vec3(.91,.474,.218);
    vec3 rose=vec3(.376,.136,.13);
    vec3 sun=vec3(1.,.854,.568);
    vec3 sky=mix(vec3(.079,.107,.194),rose,smoothstep(-.58,-.21,p.y));
    sky=mix(sky,cloud,smoothstep(-.31,.052,p.y+.02*b.w));
    float bloom=st_haze(max(0.,sd)*7.);
    sky=mix(sky,sun,.40*bloom+.12*st_haze(sd*38.));
    float streak=sin(45.*p.y+1.8*sin(x*5.+a.x)+2.*b.z)+.47*sin(85.*p.y-7.*x+c.y);
    sky+=vec3(.032,.019,.012)*streak*st_haze((p.y-sy)*9.);
    vec3 col=mix(sky,sun,1.-smoothstep(-px,px,sd));
    // Use signed independent modes for parallax, not a pan of a fixed image.
    for(int i=0;i<6;i++) {
        float k=float(i);
        float h=k*.2;
        float u=x*(3.5+.53*k)+k*4.2+q.y*(.34+.08*k)+.17*a.z*sin(k+1.);
        float valley=st_haze((x-sx+.089*sin(k*2.+q.x))*4.4);
        float ridge=-.048+.074*k+.058*valley+.025*q.w*sin(k*1.45);
        ridge+=.062*sin(u+.41*q.x)+.034*cos(u*1.83+.32*a.y)+.018*sin(3.91*u+.51*b.x);
        ridge-=.018*abs(sin(u*5.03+k+.48*b.w))+.006*abs(sin(u*11.28+.59*a.w));
        ridge+=.004*sin(u*19.8+c.x)+.0019*cos(38.5*u+c.y)+.016*b.z*cos(u*2.83);
        float d=p.y-ridge;
        float aa=max(px,.63*fwidth(d));
        float depth=max(0.,d);
        vec3 top=mix(vec3(.44,.182,.14),vec3(.011,.014,.034),sqrt(h));
        vec3 base=mix(vec3(.76,.342,.167),vec3(.0048,.008,.016),h);
        vec3 slope=mix(top,base,smoothstep(.0,.157,depth));
        float glint=st_haze((x-sx)*3.6)*st_haze(depth*38.);
        slope+=vec3(.155,.072,.023)*glint*(1.-h)*(.81+.24*a.x);
        slope+=vec3(.018,.014,.024)*sin(u*.89+.68*q.z)*(.9-.88*h);
        float fog=st_haze((p.y-.024-.069*k-.016*b.y)*21.);
        slope=mix(slope,mix(cloud,vec3(.31,.186,.168),h),fog*(.29+.16*valley)*(1.-h));
        col=mix(col,slope,smoothstep(-aa,aa,d));
    }
    return max(vec3(.0),col)*(.83+.17*st_haze(x*1.9));
}
