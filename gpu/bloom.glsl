Dot art_bloom(uint id,vec4 h,vec4 r,FIELD f){
    Dot d=rosace(h,r,f,.04,1.);
    d.p.z-=.24;
    d.p*=.85;
    d.p=ry(rx(d.p,-.22+.34*turn(f,1).y),.54*turn(f,0).x);
    d.p.xy=cmul(d.p.xy,turn(f,0));
    return d;
}
