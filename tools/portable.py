# SPDX-License-Identifier: MIT
"""Generate a single GLSL scene library for Android GLES 3 and Windows GL 3.3."""
import json,re
from pathlib import Path

def emit(out, catalog, three, body, grade):
    def src(path):return Path("gpu",path).read_text()
    # Both renderers use exactly the same Field, project() and finishColor().
    field="#define FIELD Field\n"
    uniform='\nlayout(std140) uniform Register { Field f; };\n'
    base=src("base.glsl")
    particle=field+body+uniform+"""
out vec4 flash;
void main(){
    Projected o=project(uint(gl_VertexID),f);
    gl_Position=o.pos;gl_PointSize=o.size;flash=o.color;
}"""
    point=field+base+body[body.index('vec4 light('):]+"""
in vec4 flash;
out vec4 pixel;
void main(){pixel=light(gl_PointCoord,flash);}
"""
    nib=field+base+uniform+"""
layout(location=0) in vec4 segment;
layout(location=1) in vec4 tint;
flat out vec4 line;
flat out vec4 ink;
void main(){
    vec2 a=segment.xy,b=segment.zw,d=b-a;
    float mag=length(d);d=mag>.0001?d/mag:vec2(1.,0.);
    float rad=max(.49,tint.w*.58)*2.85;
    int v=gl_VertexID;
    vec2 loc=((v&1)!=0?b+d*rad:a-d*rad)+((v&2)!=0?rad:-rad)*vec2(-d.y,d.x);
    vec2 clip=loc/f.canvas.xy;
    gl_Position=vec4(clip.x*2.-1.,1.-clip.y*2.,0.,1.);
    line=segment;ink=tint;
}"""
    stroke=field+base+uniform+"""
flat in vec4 line;
flat in vec4 ink;
out vec4 pixel;
void main(){
    vec2 a=line.xy,ba=line.zw-a;
    vec2 diff=vec2(gl_FragCoord.x,f.canvas.y-gl_FragCoord.y)-a;
    vec2 q=diff-ba*clamp(dot(diff,ba)/max(1e-8,dot(ba,ba)),0.,1.);
    float w=ink.w,s=max(.49,w*.58);
    float gain=exp2(-1.25*dot(q,q)/(s*s))*min(1.,w*.68/s);
    pixel=vec4(ink.rgb*gain,0.);
}"""
    screen="""
out vec2 uv;
void main(){
    int i=gl_VertexID;
    uv=vec2(float((i<<1)&2),float(i&2));
    gl_Position=vec4(uv*2.-1.,0.,1.);
}"""
    sample="""
in vec2 uv;
out vec4 pixel;
uniform sampler2D t0;
vec3 gather4(sampler2D t,vec2 p,float r){
    vec2 d=r/vec2(textureSize(t,0)),e=vec2(-d.x,d.y);
    return (texture(t,p-d).rgb+texture(t,p+d).rgb+texture(t,p-e).rgb+texture(t,p+e).rgb)*.25;
}"""
    reduce=sample+"""
void main(){pixel=vec4(gather4(t0,uv,.77),1.);}
"""
    finish=field+base+uniform+grade+sample+"""
uniform sampler2D t1,t2,t3,t4,t5;
void main(){
    vec3 direct=texture(t0,uv).rgb;
    vec3 halo=texture(t1,uv).rgb*.30+gather4(t2,uv,.63)*.26+gather4(t3,uv,.68)*.25+
              gather4(t4,uv,.72)*.26+gather4(t5,uv,.77)*.32;
    pixel=vec4(finishColor(uv,direct,halo,f),1.);
}"""
    classic=field+base.split("struct Dot")[0]+uniform+"""
in vec2 uv;
out vec4 pixel;
uniform sampler2D t0;
"""
    routes=[]
    for i,item in enumerate(catalog[three:]):
        k=item[0]
        classic+="\n"+Path("classic","materials",k+".glsl").read_text()+"\n"
        expr=('ink_relief' if k=='ink' else k+'_art')+'(coord,f.canvas.xy,0.,f.v[0],f.v[1],f.v[2],f.v[3].xy)'
        if k=='veil':expr='.66*pow(max('+expr+',vec3(0.)),vec3(1.81))'
        routes.append(('else ' if i else '')+'if(chosen=='+str(i)+') linearLight='+expr+';')
    classic+="""
void main(){
    int chosen=int(f.canvas.z+.5)-"""+str(three)+""";
    vec2 coord=vec2(uv.x,1.-uv.y);
    vec3 linearLight=vec3(0.);
    """+"\n    ".join(routes)+"""
    if(chosen!=1){
        float d=fract(52.982*fract(dot(floor(coord*f.canvas.xy),vec2(.06711056,.00583715))))-.5;
        linearLight+=d*(.001+.014*linearLight);
    }
    float delta=texture(t0,coord*4.).r-128./255.;
    linearLight+=delta*(chosen==1?1.8:2.1)*min(vec3(.0045)+.055*linearLight,3.*linearLight);
    vec3 L=clamp(linearLight,0.,1.);
    pixel=vec4(mix(12.92*L,1.055*pow(L,vec3(1./2.4))-.055,step(vec3(.0031308),L))*(1.-.37*f.canvas.w),1.);
}"""
    def es(code):
        # Avoid passing a large, nested Field by value through the vertex
        # program on mobile compilers. Index the source register directly.
        code=code.replace(uniform,'\n').replace(field,'')
        code=code.replace('FIELD f,','').replace(',FIELD f','')
        if key!='classic':code=code.replace('(f,','(').replace(',f,',',').replace(',f)',')')
        code=code.replace('f.v[','avsignal[')
        code=code.replace('f.canvas','avsignal[20]').replace('f.view','avsignal[21]').replace('f.tune','avsignal[22]')
        if 'avsignal[' in code:
            code='uniform highp vec4 avsignal[23];\n'+code
        assert not re.search(r'\bFIELD\b|\bf\.(?:v\[|canvas|tune|view)',code)
        return code
    with (out/'scene_data.h').open('w') as h:
        def write(s):print(s,file=h)
        write('#pragma once\nenum { AVDefault=12, AVSpatialCount=13, AVLumenCount='+str(three)+', AVCount='+str(len(catalog))+' };')
        for i,k in [(0,'AVKey'),(1,'AVName'),(2,'AVEnglish'),(3,'AVHint'),(6,'AVAccent')]:
            write('static const char *const '+k+'[AVCount] = {'+','.join(json.dumps(s[i],ensure_ascii=False) for s in catalog)+'};')
        for i,k in [(4,'AVPoints'),(5,'AVPhase'),(7,'AVFit'),(8,'AVLight')]:
            write('static const double '+k+'[AVCount] = {'+','.join(str(s[i]) for s in catalog)+'};')
        grain=Path('classic/assets.h').read_text().split('static const unsigned char grain')[1].split('};',1)[0]
        write('static const unsigned char grain'+grain+'};')
        for key,code in dict(particle=particle,point=point,nib=nib,stroke=stroke,screen=screen,reduce=reduce,finish=finish,classic=classic).items():
            def string(src):
                write('static const char av_'+key+'[] =\n'+'\n'.join(json.dumps(l+'\n') for l in src.splitlines())+';')
            if key not in ('screen','reduce'):
                write('#ifdef __ANDROID__')
                string(es(code))
                write('#else')
                string(code)
                write('#endif')
            else:string(code)
