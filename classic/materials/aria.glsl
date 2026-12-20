// SPDX-License-Identifier: MIT
// 弦金 / Aria · gilt threads over black cherry lacquer. The two ribbons are
// drawn in closed form: a signed coordinate across a folded sheet, then an
// analytic comb blurred by the footprint. No loops over individual strings.
float ar_lorentz(float x) {return 1./(1.+x*x);}
vec3 aria_art(vec2 uv,vec2 size,float pan,vec4 q,vec4 a,vec4 b,vec2 c) {
    float ratio=size.x/size.y;
    float wide=smoothstep(.55,1.7,ratio);
    vec2 p=(uv-.5)*vec2(ratio,1.)/max(1.,.52*ratio);
    p.x+=pan*min(.8,ratio);
    p.y-=.051+.029*q.y;
    float x=p.x+.48*p.y;
    float y=p.y-.24*p.x;
    float k=1.52-.47*wide;
    float angle=4.6*x*k+.38*q.x;
    vec3 coal=vec3(.0019,.0011,.0031);
    vec3 wine=vec3(.074,.0067,.0165);
    vec3 hot=vec3(1.,.739,.348);
    vec3 col=coal+wine*(.31+.08*q.w)*ar_lorentz(5.2*(y+.12*cos(4.1*x+.7*a.z)));
    col+=vec3(.009,.006,.017)*ar_lorentz(5.7*(x-.32))*ar_lorentz(4.3*(y+.23));
    for(int i=0;i<3;i++) {
        float side=float(i)-1.;
        float u=angle+1.87*side+.36*a.y*side+.21*b.w;
        float v=sin(u+.31*q.w+.13*c.y);
        float mid=(.108+.018*a.x)*v+.049*sin(1.57*u+1.9*side+.33*b.y);
        mid+=.059*side+.023*b.z*cos(3.2*x)+.012*sin(.63*u+q.z);
        float twist=sin(.69*u+side*.74+.46*q.z+.35*b.x);
        float span=.025+.106*twist*twist+.009*(1.+a.w);
        float d=(y-mid)/span;
        float edge=abs(d)-1.;
        float px=max(.0005,.56*fwidth(d));
        float cover=1.-smoothstep(-px,px,edge);
        float shine=ar_lorentz(3.9*(sin(.91*u+1.91*side+.76*c.x)+.24*d+.17*q.w));
        float silver=ar_lorentz((d+.54+.29*v)*7.);
        float strands=(d+1.)*(8.5+side*2.)+.17*sin(4.*d+u+.4*a.z);
        float delta=abs(fract(strands+.5)-.5);
        float fw=max(.001,.59*fwidth(strands));
        float threadmass=ar_lorentz(delta/max(.041,fw)) * min(1.,.069/fw);
        threadmass=mix(threadmass,.133,smoothstep(.16,.57,fw));
        vec3 copper=mix(vec3(.511,.058,.014),vec3(.83,.282,.053),.52+.4*side);
        vec3 metal=mix(copper,hot,.19+.55*shine+.21*silver);
        float power=.21+.58*shine+.26*silver+.4*ar_lorentz(twist*6.);
        float rim=ar_lorentz(edge/max(.012,px))*min(1.,.022/px);
        float bloom=ar_lorentz(max(0.,edge)*3.);
        // Dark semi-transparent fabric occludes the previous set of strings.
        col=mix(col,col*.34+wine*.32,.71*cover);
        col+=metal*power*(.77*threadmass*cover+.55*rim+.059*bloom);
        col+=hot*.135*shine*ar_lorentz(edge*4.);
    }
    float quiet=smoothstep(.0,.3,uv.y)*(1.-.72*smoothstep(.76,1.,uv.y));
    return col*(.32+.68*quiet);
}
