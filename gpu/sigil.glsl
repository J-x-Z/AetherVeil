// Deep field: a sparse point layer behind the analytic vector chronometer.
Dot art_sigil(uint id,vec4 h,vec4 r,FIELD f) {
    vec2 a=turn(f,0);
    vec2 p=(h.xy-.5)*vec2(4.7,4.9);
    float q=spectrum(f,int(r.y*32.));
    p+=.012*cmul(cis(r.y*TAU),turn(f,1));
    float gain=.016+.086*pow8(r.x)*(.25+q);
    if(r.w<.45){
        p=vec2(.19+1.01*h.x,.13+.44*(h.y-.5)+.107*wave(4.*h.x+2.*h.y,a));
        gain=.002*pow4(h.z);
    }
    return photon(vec3(p,0.),vec3(.39,.62,1.)*gain,1.08+1.35*h.z);
}
