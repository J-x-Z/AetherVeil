static const char program[] =
"// SPDX-License-Identifier: MIT\n"
"// Linear half-size art pass and sRGB output. Clock only reaches the Aether sampler.\n"
"#include <metal_stdlib>\n"
"using namespace metal;\n"
"// SPDX-License-Identifier: MIT\n"
"// Folded light. Three Z moments move the surface. The signed difference\n"
"// in pair correlations sets the optical separation at the sheet crossing.\n"
"// UV is in screen space. All distances below are in fractions of screen height.\n"
"float veil_glow(float d) { return 1.0f/(1.0f+d*d); }\n"
"\n"
"float3 veil_sheet(float3 base,float d,float width,float along,float caustic,\n"
"        float3 milk,float3 glass,float pixel) {\n"
"    // A steep, nearly horizontal fold spans several texels along d. Filter\n"
"    // the edge and the narrow highlight over that actual footprint.\n"
"    float footprint=max(pixel,.67f*fwidth(d));\n"
"    float across=d/width;\n"
"    float halo=veil_glow(d*32.0f);\n"
"    float rim=veil_glow(d/max(.00155f,footprint))*sqrt(min(1.f,.0022f/footprint));\n"
"    float3 radiance=milk*(.22f+caustic);\n"
"    float3 glint=radiance*(.11f*halo+.47f*rim);\n"
"    // Most of the frame only sees scattered light from this fold.\n"
"    if (d<=-footprint || across>=1.18f) { return base+glint; }\n"
"    float entry=smoothstep(-footprint,footprint,d);\n"
"    float exit=1.0f-smoothstep(.36f,1.18f,across);\n"
"    float u=max(0.0f,across);\n"
"    float filament=veil_glow((u-.056f)*45.0f);\n"
"    // Nonuniform thread spacing. Fade the fine structure below Nyquist.\n"
"    float freq=136.0f+35.0f*sin(6.3f*along);\n"
"    float lines=(1.0f-smoothstep(.7f,2.8f,footprint*freq/width))*\n"
"        sin((sqrt(u+.055f)-.235f)*freq+4.0f*sin(3.2f*along));\n"
"    float lens=veil_glow((u-.19f-.084f*sin(7.0f*along))*8.8f);\n"
"    float3 body=mix(glass,milk,.41f*exp(-u*5.7f)+.19f*lens);\n"
"    body*=.39f+caustic*(.55f+.20f*lens+.060f*lines);\n"
"    float3 through=base*(.32f+.22f*u)+body;\n"
"    float3 c=mix(base,through,entry*exit);\n"
"    return c+glint+radiance*(.075f*entry*filament);\n"
"}\n"
"\n"
"// Independent signed spatial modes. No qubit count or timer in the shader:\n"
"// an unoccupied band is exactly dark. Work is bounded by three uniform\n"
"// branches regardless of the width of the simulated circuit.\n"
"float3 veil_art(float2 uv,float2 size,float pan,float4 f,float4 near_field,float4 far_field,float2 prism) {\n"
"    float aspect=size.x/size.y;\n"
"    float h=max(1.0f,aspect*.84f);\n"
"    float pixel=1.45f/(size.y*h);\n"
"    float2 p=(uv-.5f)*float2(aspect,1.f)/h;\n"
"    p.x+=pan*min(aspect,.8f);\n"
"    // A dark, open volume behind three optically overlapping folds.\n"
"    float a=p.y+.27f*p.x+.014f*sin(13.f*p.x+5.3f*p.y+.64f*f.x);\n"
"    float x=p.x-.24f*p.y;\n"
"    float first=dot(near_field,near_field);\n"
"    float second=dot(far_field,far_field);\n"
"    float last=dot(prism,prism);\n"
"    if (first>0.f) {\n"
"        a+=.047f*near_field.x*cos(7.f*x-4.f*a)+.031f*near_field.z*sin(8.f*a+4.f*x);\n"
"        x+=.049f*near_field.y*cos(7.6f*a)+.022f*near_field.w*sin(13.f*a-5.f*x);\n"
"    }\n"
"    if (second>0.f) {\n"
"        x+=.048f*far_field.z*sin(9.f*a+4.f*x)+.025f*far_field.y*cos(18.f*a+5.f*x);\n"
"        a+=.04f*far_field.x*sin(13.f*x+2.f*a)+.028f*far_field.w*cos(9.f*x-7.f*a);\n"
"    }\n"
"    float s=sin(6.3f*a+.43f*f.x-.26f);\n"
"    float basin=x-.218f*s+.045f*f.y;\n"
"    float3 c=mix(float3(.046f,.077f,.103f),float3(.176f,.314f,.343f),veil_glow(basin*4.8f));\n"
"    c+=float3(.113f,.042f,.012f)*veil_glow((a-.24f)*4.8f+2.6f*x);\n"
"    if (first>0.f) {\n"
"        // A pale, cool return inside the back face. Its contour and point\n"
"        // of strongest reflection travel independently of the main lip.\n"
"        float arc=x+.072f+.147f*cos(6.45f*a+.75f*near_field.x)\n"
"            +.046f*near_field.y+.038f*sin(14.f*a+.83f*near_field.z);\n"
"        float lamp=veil_glow(5.9f*(a+.17f-.17f*near_field.w));\n"
"        float3 ray=veil_sheet(c,arc,.14f+.043f*sin(8.1f*a+near_field.y),a-.1f*near_field.w,lamp,\n"
"            float3(.87f,.827f,1.f),float3(.234f,.225f,.47f),pixel);\n"
"        c=mix(c,ray,.87f*first/(.18f+first));\n"
"    }\n"
"    float shell=basin+.098f+.085f*cos(9.f*a-.65f*f.z);\n"
"    float glow=veil_glow(6.2f*(a+.145f+.082f*f.z));\n"
"    c=veil_sheet(c,-shell,.19f+.059f*s,a,glow,float3(.62f,.85f,.95f),float3(.106f,.256f,.373f),pixel);\n"
"    float blade=x+.18f*sin(5.4f*a-.64f+.35f*f.z)+.028f*f.y+.047f+.018f*sin(12.4f*a+.8f*f.x);\n"
"    float tint=veil_glow((a-.075f-.112f*f.x)*5.7f);\n"
"    c=veil_sheet(c,-blade,.115f+.047f*cos(8.2f*a+.71f*f.y),a+.05f*f.z,tint,\n"
"        float3(1.f,.824f,.601f),float3(.405f,.211f,.146f),pixel);\n"
"    if (second>0.f) {\n"
"        float echo=x+.185f*sin(6.8f*a-2.1f+.58f*far_field.x)+.034f*far_field.z\n"
"            +.041f*cos(14.5f*a+.78f*far_field.w);\n"
"        float reflection=veil_glow(5.6f*(a-.09f-.15f*far_field.y));\n"
"        float3 ray=veil_sheet(c,-echo,.105f+.044f*sin(10.f*a+far_field.x),a-.13f*far_field.y,\n"
"            reflection,float3(.988f,.878f,.675f),float3(.455f,.264f,.246f),pixel);\n"
"        c=mix(c,ray,.86f*second/(.18f+second));\n"
"    }\n"
"    float eddy=.22f*sin(6.5f*a+.18f+.37f*f.y)+.065f*cos(11.6f*a-.49f*f.x)+.017f*sin(16.f*a-.5f*f.z);\n"
"    float lip=x+eddy-.068f+.054f*f.x;\n"
"    float catchlight=veil_glow((a+.065f-.098f*f.y)*6.1f)+.58f*veil_glow((a-.304f-.12f*f.y)*9.f);\n"
"    float sheet_span=.226f+.109f*sin(7.9f*a+.46f*f.z);\n"
"    c=veil_sheet(c,lip,sheet_span,a+.06f*f.z,catchlight,float3(.77f,.982f,.897f),float3(.082f,.412f,.378f),pixel);\n"
"    float curl=lip-.55f*sheet_span+.063f*sin(8.8f*a+.37f*f.y);\n"
"    c=veil_sheet(c,curl,.25f-.06f*s,a+.2f*f.y,.62f*veil_glow(5.5f*(a-.16f+.126f*f.z)),\n"
"        float3(.474f,.809f,.792f),float3(.075f,.179f,.203f),pixel);\n"
"    if (last>0.f) {\n"
"        // A narrow glass return catches the front, with separate refraction\n"
"        // and dispersion. Filter the contour over the physical pixel area.\n"
"        float slope=.51f+.34f*cos(7.f*a+.71f*prism.y);\n"
"        float ridge=lip-slope*sheet_span+.044f*sin(16.f*a+1.12f*prism.x);\n"
"        float line=max(1.7f*pixel,.81f*fwidth(ridge));\n"
"        float edge=veil_glow(ridge/line)+.34f*veil_glow(ridge/.024f);\n"
"        float dispersion=.5f+.45f*sin(12.f*a+prism.x-prism.y);\n"
"        c+=mix(float3(.136f,.254f,.354f),float3(.42f,.282f,.217f),dispersion)*edge*last/(.24f+last);\n"
"    }\n"
"    // A thin film caught between the amber and jade folds. The fourth\n"
"    // channel is deliberately isolated here so a product-state control\n"
"    // gives zero fringes, with no additional clock or random texture.\n"
"    float2 lens=float2(lip-.057f,blade+.048f);\n"
"    float distance2=dot(lens,lens);\n"
"    float spread=abs(f.w);\n"
"    float focus=smoothstep(.0f,.16f,spread)*(1.f-smoothstep(.004f,.036f,distance2));\n"
"    focus*=smoothstep(-.012f,.032f,lip)*(1.f-smoothstep(.041f,.15f,blade));\n"
"    float phase=178.f*(sqrt(.00072f+distance2)-.027f)+17.f*f.w;\n"
"    float filter_width=fwidth(phase);\n"
"    if (focus>.001f) {\n"
"        float detail=1.f-smoothstep(.85f,2.65f,filter_width);\n"
"        float3 spectral=cos(float3(.98f,1.f,1.02f)*phase+float3(-.28f,.0f,.28f));\n"
"        float3 film=mix(float3(.98f,.74f,.51f),float3(.53f,.85f,.97f),smoothstep(-.15f,.15f,f.w));\n"
"        float3 fringe=.5f+.5f*spectral;\n"
"        fringe*=fringe;\n"
"        fringe*=fringe;\n"
"        fringe*=fringe;\n"
"        c+=focus*(.032f*film+detail*(.28f*fringe*film-.046f));\n"
"    }\n"
"    // Soft optical roll-off, not a vignette moving with the finger.\n"
"    c*=.72f+.28f*smoothstep(.0f,.22f,uv.y)*(1.f-smoothstep(.76f,1.f,uv.y));\n"
"    return c/(.96f+.16f*c);\n"
"}\n"
"\n"
"// SPDX-License-Identifier: MIT\n"
"// Ink tide. A dark relief drawn with level curves, in linear light.\n"
"// The only moving inputs are the interpolated circuit observables and pan.\n"
"// Fade dense contours across the pixel footprint instead of sparkling at\n"
"// subpixel widths. No noise, time, moving point lights or texture reads.\n"
"float3 ink_relief(float2 uv,float2 size,float pan,float4 q,float4 a,float4 b,float2 c) {\n"
"    float aspect=size.x/size.y;\n"
"    float2 p=(uv-.5f)*float2(aspect,1.f)/max(1.f,aspect*.85f);\n"
"    p.x+=pan*min(aspect,.8f);\n"
"    float x=p.x+.38f*p.y;\n"
"    float y=p.y-.38f*p.x;\n"
"    float neck=sin(5.2f*y+.25f*q.x-.27f);\n"
"    float k=x+.138f*neck+.037f*q.z;\n"
"    float h=y+.074f*sin(7.3f*k+q.y*.39f);\n"
"    k+=.028f*a.x*sin(10.f*h)+.019f*a.z*cos(16.f*h+3.f*x);\n"
"    h+=.023f*a.y*sin(8.f*k-5.f*h)+.022f*a.w*cos(12.f*k);\n"
"    k+=.018f*b.x*sin(13.f*h-6.f*k)+.012f*b.w*cos(18.f*h);\n"
"    h+=.016f*b.y*cos(11.f*k+8.f*h)+.013f*b.z*sin(15.f*k-7.f*h);\n"
"    // Two asymmetric basins share a saddle. The third-order tilt makes the\n"
"    // illuminated banks turn around rather than forming concentric rings.\n"
"    float left=length(float2(1.18f*(k+.185f+.025f*q.y),.65f*(h+.27f+.032f*q.x)));\n"
"    float right=length(float2(k-.218f+.018f*q.x,.74f*(h-.24f-.032f*q.z)));\n"
"    float join=clamp(.5f+.5f*(right-left)/.22f,0.f,1.f);\n"
"    float d=mix(right,left,join)-.22f*join*(1.f-join);\n"
"    float v=d-.157f+.022f*sin(13.f*h+2.f*x+q.w*.79f)+.032f*q.w;\n"
"    v+=.007f*(c.x*cos(19.f*x+11.f*h)+c.y*sin(18.f*h-5.f*x));\n"
"    float phase=v*39.f+.51f*sin(21.f*v)+.3f*q.y;\n"
"    float footprint=max(.001f,fwidth(phase));\n"
"    float lines=abs(fract(phase+.5f)-.5f);\n"
"    float core=.065f+min(.30f,footprint*.66f);\n"
"    float stroke=(1.f-smoothstep(0.f,core,lines))*(.068f/core)*(1.f-smoothstep(.3f,.86f,footprint));\n"
"    float shelf=1.f/(1.f+v*v*161.f);\n"
"    float light=1.f/(1.f+pow(abs(v+.014f)*22.f,2.f));\n"
"    float back=1.f/(1.f+pow(abs(v-.077f)*36.f,2.f));\n"
"    float azimuth=.52f+.48f*sin(11.f*h+8.f*k-.44f*q.z);\n"
"    float3 cool=mix(float3(.007f,.016f,.029f),float3(.028f,.074f,.072f),azimuth);\n"
"    float3 warm=float3(.061f,.037f,.022f);\n"
"    float3 bank=mix(cool,warm,smoothstep(.01f,.23f,h)*(.66f+.23f*neck));\n"
"    float3 body=float3(.00072f,.00111f,.00166f)+float3(.0005f,.0009f,.0011f)*shelf;\n"
"    body+=bank*(.16f*light+.075f*back+.023f*shelf);\n"
"    body+=bank*stroke*(.9f*light+.23f*back+.16f*shelf);\n"
"    return min(body,float3(.075f))*(1.f-.48f*smoothstep(.33f,.58f,length(p)));\n"
"}\n"
"\n"
"// SPDX-License-Identifier: MIT\n"
"// Selene. Isotropic lunar disc; distant, compressed waves reflect the limb.\n"
"// Only the interpolated signed moments can move the scene.\n"
"float sl_lobe(float x) { return 1.f/(1.f+x*x); }\n"
"float3 selene_art(float2 uv, float2 size, float pan, float4 q, float4 a, float4 b, float2 c) {\n"
"    float aspect=size.x/size.y;\n"
"    float wide=smoothstep(.65f,1.7f,aspect);\n"
"    float2 p=(uv-.5f)*float2(aspect,1.f);\n"
"    p.x+=pan*min(aspect,.8f);\n"
"    float horizon=.146f+.019f*q.y;\n"
"    float radius=.151f*min(1.f,1.75f*aspect);\n"
"    float mx=aspect*(.108f*wide+.026f*q.x)+.012f*a.z;\n"
"    float my=-.046f+.034f*q.z+.011f*b.w;\n"
"    float2 sky=p-float2(mx,my);\n"
"    float dist=length(sky);\n"
"    float d=dist-radius;\n"
"    float px=max(.0006f,1.85f/size.y);\n"
"    float2 offset=radius*float2(.13f+.074f*q.y+.039f*a.y,-.09f+.071f*q.x-.08f*q.w);\n"
"    float cut=length(sky-offset)-radius*(.985f+.033f*a.x);\n"
"    float side=.5f+.5f*dot(sky/max(.001f,dist),float2(-.8f,.6f));\n"
"    float3 blue=float3(.0021f,.0043f,.016f);\n"
"    float3 mist=float3(.024f,.084f,.173f);\n"
"    float3 gold=float3(1.f,.65f,.38f);\n"
"    float3 ice=float3(.36f,.75f,1.f);\n"
"    float3 edge=mix(ice,gold,smoothstep(.24f,.84f,side+.28f*q.w));\n"
"    float halo=sl_lobe(d*9.f)*(.38f+.62f*side);\n"
"    float3 air=blue+mist*(.37f*sl_lobe((p.y-horizon)*5.f)+1.1f*halo);\n"
"    air+=edge*(.105f*sl_lobe(d*36.f)+.050f*halo);\n"
"    air+=float3(.092f,.048f,.056f)*sl_lobe((p.y-horizon+.014f)*22.f)*sl_lobe((p.x-mx)*2.9f);\n"
"    float disc=1.f-smoothstep(-px,px,d);\n"
"    float cover=1.f-smoothstep(-px,px,cut);\n"
"    float point=sl_lobe((sky.y+.028f+.09f*a.w+.058f*q.w)*26.f);\n"
"    float3 moon=edge*(.38f+.36f*side+.13f*point)+ice*.094f;\n"
"    float3 col=mix(air,moon,disc);\n"
"    float3 shadow=blue*.65f+mist*(.13f+.18f*side)*sl_lobe(cut*21.f);\n"
"    col=mix(col,shadow,cover*disc);\n"
"    col+=edge*sl_lobe(d/max(.0012f,px))*(.17f+.54f*side+.44f*point);\n"
"    col+=float3(.4f,.61f,.87f)*sl_lobe(cut/max(.001f,px))*.094f*disc;\n"
"    // The azimuthal glint gets longer as the correlation contrast increases.\n"
"    float ray=sl_lobe((sky.y-.057f-.014f*b.y)*430.f)*sl_lobe((sky.x+radius)*12.f);\n"
"    col+=gold*ray*(.13f+.32f*abs(q.w));\n"
"    float z=max(0.f,p.y-horizon);\n"
"    float x=p.x-mx;\n"
"    float s=log(1.f+z*14.f);\n"
"    float phase=52.f*s+2.3f*q.z+1.9f*a.y+.9f*b.x;\n"
"    float bend=sin(x*31.f+4.f*s+1.4f*b.z)+.56f*sin(x*64.f-9.f*s+1.8f*c.x);\n"
"    float ripple=sin(phase+1.37f*bend)+.48f*sin(2.37f*phase-2.7f*bend+2.f*c.y+3.f*x);\n"
"    float drift=.015f*sin(phase*.38f+1.7f*q.y)+.019f*ripple+.017f*a.z;\n"
"    float spread=.024f+.15f*z+.008f*b.w;\n"
"    float beam=sl_lobe((x+.061f+drift+.036f*q.x)/spread);\n"
"    float beam2=sl_lobe((x-.118f+drift)/(.03f+.08f*z));\n"
"    float shimmer=smoothstep(.3f,1.36f,ripple+.22f*a.x);\n"
"    float detail=1.f-smoothstep(1.1f,3.8f,fwidth(phase));\n"
"    float glint=mix(.22f,shimmer,detail);\n"
"    float fade=sl_lobe(z*5.3f);\n"
"    float3 water=blue*(.47f+.32f*fade)+mist*(.18f+.06f*ripple*detail)*fade;\n"
"    water+=mix(gold,ice,.28f)*beam*(.058f+.51f*glint)*fade;\n"
"    water+=ice*(beam2*.16f+.032f)*glint*fade;\n"
"    col=mix(col,water,smoothstep(-px,px,p.y-horizon));\n"
"    col+=ice*.041f*sl_lobe((p.y-horizon)/px)*sl_lobe(x*3.f);\n"
"    return col*(.74f+.26f*sl_lobe(p.x*1.8f));\n"
"}\n"
"// SPDX-License-Identifier: MIT\n"
"// Strata. Six cut-paper mountain profiles recede through warm morning fog.\n"
"float st_haze(float x) {return 1.f/(1.f+x*x);}\n"
"float3 strata_art(float2 uv, float2 size, float pan, float4 q, float4 a, float4 b, float2 c) {\n"
"    float aspect=size.x/size.y;\n"
"    float2 p=(uv-.5f)*float2(aspect,1.f);\n"
"    p.x+=pan*min(.8f,aspect);\n"
"    float x=p.x;\n"
"    float sx=-aspect*(.055f+.065f*smoothstep(.6f,1.6f,aspect))+.038f*q.x;\n"
"    float sy=-.091f+.023f*q.z+.013f*b.y;\n"
"    float r=.058f*min(1.f,aspect*1.7f);\n"
"    float sd=length(p-float2(sx,sy))-r;\n"
"    float px=max(1.6f/size.y,.00045f);\n"
"    float3 cloud=float3(.91f,.474f,.218f);\n"
"    float3 rose=float3(.376f,.136f,.13f);\n"
"    float3 sun=float3(1.f,.854f,.568f);\n"
"    float3 sky=mix(float3(.079f,.107f,.194f),rose,smoothstep(-.58f,-.21f,p.y));\n"
"    sky=mix(sky,cloud,smoothstep(-.31f,.052f,p.y+.02f*b.w));\n"
"    float bloom=st_haze(max(0.f,sd)*7.f);\n"
"    sky=mix(sky,sun,.40f*bloom+.12f*st_haze(sd*38.f));\n"
"    float streak=sin(45.f*p.y+1.8f*sin(x*5.f+a.x)+2.f*b.z)+.47f*sin(85.f*p.y-7.f*x+c.y);\n"
"    sky+=float3(.032f,.019f,.012f)*streak*st_haze((p.y-sy)*9.f);\n"
"    float3 col=mix(sky,sun,1.f-smoothstep(-px,px,sd));\n"
"    // Use signed independent modes for parallax, not a pan of a fixed image.\n"
"    for(int i=0;i<6;i++) {\n"
"        float k=float(i);\n"
"        float h=k*.2f;\n"
"        float u=x*(3.5f+.53f*k)+k*4.2f+q.y*(.34f+.08f*k)+.17f*a.z*sin(k+1.f);\n"
"        float valley=st_haze((x-sx+.089f*sin(k*2.f+q.x))*4.4f);\n"
"        float ridge=-.048f+.074f*k+.058f*valley+.025f*q.w*sin(k*1.45f);\n"
"        ridge+=.062f*sin(u+.41f*q.x)+.034f*cos(u*1.83f+.32f*a.y)+.018f*sin(3.91f*u+.51f*b.x);\n"
"        ridge-=.018f*abs(sin(u*5.03f+k+.48f*b.w))+.006f*abs(sin(u*11.28f+.59f*a.w));\n"
"        ridge+=.004f*sin(u*19.8f+c.x)+.0019f*cos(38.5f*u+c.y)+.016f*b.z*cos(u*2.83f);\n"
"        float d=p.y-ridge;\n"
"        float aa=max(px,.63f*fwidth(d));\n"
"        float depth=max(0.f,d);\n"
"        float3 top=mix(float3(.44f,.182f,.14f),float3(.011f,.014f,.034f),sqrt(h));\n"
"        float3 base=mix(float3(.76f,.342f,.167f),float3(.0048f,.008f,.016f),h);\n"
"        float3 slope=mix(top,base,smoothstep(.0f,.157f,depth));\n"
"        float glint=st_haze((x-sx)*3.6f)*st_haze(depth*38.f);\n"
"        slope+=float3(.155f,.072f,.023f)*glint*(1.f-h)*(.81f+.24f*a.x);\n"
"        slope+=float3(.018f,.014f,.024f)*sin(u*.89f+.68f*q.z)*(.9f-.88f*h);\n"
"        float fog=st_haze((p.y-.024f-.069f*k-.016f*b.y)*21.f);\n"
"        slope=mix(slope,mix(cloud,float3(.31f,.186f,.168f),h),fog*(.29f+.16f*valley)*(1.f-h));\n"
"        col=mix(col,slope,smoothstep(-aa,aa,d));\n"
"    }\n"
"    return max(float3(.0f),col)*(.83f+.17f*st_haze(x*1.9f));\n"
"}\n"
"// SPDX-License-Identifier: MIT\n"
"// Aurora. Two luminous hems and an asymmetric veil of parallel light shafts.\n"
"float au_halo(float x) {return 1.f/(1.f+x*x);}\n"
"float3 aurora_art(float2 uv, float2 size, float pan, float4 q, float4 a, float4 b, float2 c) {\n"
"    float aspect=size.x/size.y;\n"
"    float2 p=(uv-.5f)*float2(aspect,1.f)/max(1.f,aspect*.57f);\n"
"    p.x+=pan*min(aspect,.8f);\n"
"    float x=p.x+.29f*p.y;\n"
"    float y=p.y-.13f*p.x;\n"
"    float bend=x+.062f*sin(y*7.1f+q.y)+.027f*a.w*cos(4.7f*x+8.f*y);\n"
"    float pixel=1.8f/size.y;\n"
"    float3 col=float3(.0013f,.0021f,.0089f)+float3(.013f,.014f,.061f)*au_halo(4.f*(y+.096f));\n"
"    // Sparse stars fixed in screen space; no changing noise or time texture.\n"
"    float2 cell=p*54.f;\n"
"    float2 id=floor(cell);\n"
"    float3 v=fract(float3(id.x,id.y,id.x)*float3(.1031f,.1030f,.0973f));\n"
"    v+=dot(v,v.yzx+33.33f);\n"
"    float3 star=fract((v.xxy+v.yzz)*v.zyx);\n"
"    float diam=max(.041f,pixel*32.f);\n"
"    float st=length(fract(cell)-(.19f+.62f*star.xy));\n"
"    float shine=1.f-smoothstep(.0f,diam*1.75f,st);\n"
"    col+=float3(.57f,.73f,1.f)*shine*smoothstep(.93f,1.f,star.z)*min(1.f,.05f/diam)*.48f;\n"
"    for(int i=0;i<2;i++) {\n"
"        float j=float(i);\n"
"        float u=bend+.067f*j+.023f*a.x*sin(12.f*y+q.x)+.024f*c.x;\n"
"        float h=.086f+.107f*sin(5.8f*u+q.x*.64f-.6f+j*2.4f)+.032f*cos(13.f*u+.7f*a.y+1.3f*j);\n"
"        h+=.017f*sin(24.f*u+.71f*b.x+2.6f*j)+.026f*b.z*cos(8.7f*u)+.027f*q.z-.123f*j;\n"
"        float d=h-y+.025f*q.w*sin(11.f*u);\n"
"        float aa=max(pixel,.66f*fwidth(d));\n"
"        float shade=.54f+.36f*sin(7.f*u+1.7f*b.w+j*1.2f)+.095f*a.z;\n"
"        float phase=191.f*u+5.f*sin(17.f*u+1.4f*b.y)+4.3f*c.y;\n"
"        float band=.73f+.13f*cos(phase)+.074f*sin(phase*1.71f+1.9f*a.z)+.08f*sin(phase*.51f);\n"
"        band=mix(band,.73f,smoothstep(.75f,2.8f,fwidth(phase)));\n"
"        float3 green=float3(.038f,.7f,.374f);\n"
"        float3 lilac=float3(.376f,.119f,.716f);\n"
"        float3 frost=float3(.092f,.46f,.64f);\n"
"        float3 feet=mix(green,frost,.5f+.5f*sin(5.3f*u+1.3f*q.y+1.41f*j));\n"
"        float3 tint=mix(feet,lilac,smoothstep(.004f,.188f,d+.074f*j+.054f*q.w));\n"
"        float fan=exp(-max(0.f,d)*(9.3f-2.f*a.w))*smoothstep(-aa,.014f+aa,d);\n"
"        float hem=au_halo(d/max(.006f,aa));\n"
"        float halo=au_halo(d*13.f);\n"
"        col+=(tint*fan*band+.14f*feet*hem+feet*.119f*halo)*(.17f+.81f*shade)*(1.f-.46f*j);\n"
"    }\n"
"    float fall=smoothstep(.42f,.92f,uv.y);\n"
"    return col*(1.f-.79f*fall)*(.67f+.33f*smoothstep(.0f,.34f,uv.y));\n"
"}\n"
"// SPDX-License-Identifier: MIT\n"
"// Porcelain. Nested lipid-thin ceramic petals. Three directional highlights\n"
"// move independently; copper inlay along two edges is footprint filtered.\n"
"float pc_lamp(float x) {return 1.f/(1.f+x*x);}\n"
"float3 porcelain_art(float2 uv, float2 size, float pan, float4 q, float4 a, float4 b, float2 c) {\n"
"    float aspect=size.x/size.y;\n"
"    float wide=smoothstep(.58f,1.75f,aspect);\n"
"    float2 p=(uv-.5f)*float2(aspect,1.f);\n"
"    p.x+=pan*min(aspect,.8f);\n"
"    p-=float2((.046f+.076f*wide)*aspect+.022f*q.x,.071f+.036f*q.y);\n"
"    p/=min(1.49f,.72f+.45f*aspect);\n"
"    float px=1.7f/size.y;\n"
"    float3 celadon=float3(.103f,.347f,.354f);\n"
"    float3 glaze=float3(.526f,.762f,.684f);\n"
"    float3 cream=float3(.946f,.811f,.614f);\n"
"    float3 col=mix(glaze,cream,.5f+.42f*sin(4.7f*p.x-2.4f*p.y+.57f*a.z));\n"
"    col*=.75f+.25f*pc_lamp(2.8f*(p.y+.27f));\n"
"    for(int i=0;i<7;i++) {\n"
"        float k=float(i);\n"
"        float angle=.43f+.977f*k+.24f*q.z+.089f*a.y*sin(k)+.065f*c.x;\n"
"        float2 axis=float2(cos(angle),sin(angle));\n"
"        float2 t=float2(dot(p,axis),dot(p,float2(-axis.y,axis.x)));\n"
"        float span=.568f-.067f*k+.021f*b.w*sin(2.2f*k);\n"
"        float x=t.x/span;\n"
"        float y=t.y/span;\n"
"        y-=.19f*x*x+.084f*a.w*x+.054f*sin(3.6f*x+k+.5f*q.x);\n"
"        float d=span*(length(float2(x-.232f,(y-.074f-.047f*b.y)*(1.14f+.08f*a.x)))-.73f);\n"
"        d+=.009f*b.z*sin(13.f*t.x+k)+.011f*q.w*cos(17.f*t.y+k)+.004f*c.y*cos(16.f*t.x-8.f*t.y);\n"
"        float aa=max(px,.62f*fwidth(d));\n"
"        float shade=pc_lamp(max(.0f,d)*16.f/(.3f+span));\n"
"        col*=1.f-.36f*shade;\n"
"        float inside=max(0.f,-d);\n"
"        float lip=pc_lamp(inside*83.f);\n"
"        float gloss=pc_lamp(inside*11.f);\n"
"        float lamp=.5f+.5f*cos(3.38f*x-1.6f*y+.42f*b.x+k+.69f*a.z);\n"
"        float3 base=mix(celadon,glaze,.31f+.27f*cos(k*1.84f+q.y)+.28f*lamp);\n"
"        base=mix(base,cream,lamp*gloss*(.63f+.12f*q.x));\n"
"        float3 body=base*(.64f+.36f*gloss)+float3(.16f,.166f,.154f)*lip;\n"
"        body+=float3(.048f,.057f,.055f)*pc_lamp((inside-.036f)*75.f)*(1.f-lamp);\n"
"        body*=.97f+.03f*sin(24.f*t.y+c.x);\n"
"        col=mix(col,body,1.f-smoothstep(-aa,aa,d));\n"
"        if(i==2 || i==5) {\n"
"            float line=pc_lamp((d+.005f)/max(aa,.0014f))*min(1.f,.0022f/aa);\n"
"            float3 brass=mix(float3(.284f,.115f,.034f),float3(1.f,.714f,.289f),lamp);\n"
"            col=mix(col,brass,.81f*line);\n"
"        }\n"
"    }\n"
"    return col*(.89f+.11f*pc_lamp((uv.y-.5f)*3.f));\n"
"}\n"
"// SPDX-License-Identifier: MIT\n"
"// 弦金 / Aria · gilt threads over black cherry lacquer. The two ribbons are\n"
"// drawn in closed form: a signed coordinate across a folded sheet, then an\n"
"// analytic comb blurred by the footprint. No loops over individual strings.\n"
"float ar_lorentz(float x) {return 1.f/(1.f+x*x);}\n"
"float3 aria_art(float2 uv,float2 size,float pan,float4 q,float4 a,float4 b,float2 c) {\n"
"    float ratio=size.x/size.y;\n"
"    float wide=smoothstep(.55f,1.7f,ratio);\n"
"    float2 p=(uv-.5f)*float2(ratio,1.f)/max(1.f,.52f*ratio);\n"
"    p.x+=pan*min(.8f,ratio);\n"
"    p.y-=.051f+.029f*q.y;\n"
"    float x=p.x+.48f*p.y;\n"
"    float y=p.y-.24f*p.x;\n"
"    float k=1.52f-.47f*wide;\n"
"    float angle=4.6f*x*k+.38f*q.x;\n"
"    float3 coal=float3(.0019f,.0011f,.0031f);\n"
"    float3 wine=float3(.074f,.0067f,.0165f);\n"
"    float3 hot=float3(1.f,.739f,.348f);\n"
"    float3 col=coal+wine*(.31f+.08f*q.w)*ar_lorentz(5.2f*(y+.12f*cos(4.1f*x+.7f*a.z)));\n"
"    col+=float3(.009f,.006f,.017f)*ar_lorentz(5.7f*(x-.32f))*ar_lorentz(4.3f*(y+.23f));\n"
"    for(int i=0;i<3;i++) {\n"
"        float side=float(i)-1.f;\n"
"        float u=angle+1.87f*side+.36f*a.y*side+.21f*b.w;\n"
"        float v=sin(u+.31f*q.w+.13f*c.y);\n"
"        float mid=(.108f+.018f*a.x)*v+.049f*sin(1.57f*u+1.9f*side+.33f*b.y);\n"
"        mid+=.059f*side+.023f*b.z*cos(3.2f*x)+.012f*sin(.63f*u+q.z);\n"
"        float twist=sin(.69f*u+side*.74f+.46f*q.z+.35f*b.x);\n"
"        float span=.025f+.106f*twist*twist+.009f*(1.f+a.w);\n"
"        float d=(y-mid)/span;\n"
"        float edge=abs(d)-1.f;\n"
"        float px=max(.0005f,.56f*fwidth(d));\n"
"        float cover=1.f-smoothstep(-px,px,edge);\n"
"        float shine=ar_lorentz(3.9f*(sin(.91f*u+1.91f*side+.76f*c.x)+.24f*d+.17f*q.w));\n"
"        float silver=ar_lorentz((d+.54f+.29f*v)*7.f);\n"
"        float strands=(d+1.f)*(8.5f+side*2.f)+.17f*sin(4.f*d+u+.4f*a.z);\n"
"        float delta=abs(fract(strands+.5f)-.5f);\n"
"        float fw=max(.001f,.59f*fwidth(strands));\n"
"        float threadmass=ar_lorentz(delta/max(.041f,fw)) * min(1.f,.069f/fw);\n"
"        threadmass=mix(threadmass,.133f,smoothstep(.16f,.57f,fw));\n"
"        float3 copper=mix(float3(.511f,.058f,.014f),float3(.83f,.282f,.053f),.52f+.4f*side);\n"
"        float3 metal=mix(copper,hot,.19f+.55f*shine+.21f*silver);\n"
"        float power=.21f+.58f*shine+.26f*silver+.4f*ar_lorentz(twist*6.f);\n"
"        float rim=ar_lorentz(edge/max(.012f,px))*min(1.f,.022f/px);\n"
"        float bloom=ar_lorentz(max(0.f,edge)*3.f);\n"
"        // Dark semi-transparent fabric occludes the previous set of strings.\n"
"        col=mix(col,col*.34f+wine*.32f,.71f*cover);\n"
"        col+=metal*power*(.77f*threadmass*cover+.55f*rim+.059f*bloom);\n"
"        col+=hot*.135f*shine*ar_lorentz(edge*4.f);\n"
"    }\n"
"    float quiet=smoothstep(.0f,.3f,uv.y)*(1.f-.72f*smoothstep(.76f,1.f,uv.y));\n"
"    return col*(.32f+.68f*quiet);\n"
"}\n"
"// SPDX-License-Identifier: MIT\n"
"// 浅屿 / Shoal · aerial shallows. Sand, the retreating tide and refracted\n"
"// wavefronts are separate fields; each is advected by a different moment.\n"
"float sh_lens(float x) {return 1.f/(1.f+x*x);}\n"
"float3 shoal_art(float2 uv,float2 size,float pan,float4 q,float4 a,float4 b,float2 c) {\n"
"    float ratio=size.x/size.y;\n"
"    float2 p=(uv-.5f)*float2(ratio,1.f);\n"
"    p.x+=pan*min(.8f,ratio);\n"
"    p.x/=max(1.f,ratio*.48f);\n"
"    float x=p.x-.18f*p.y;\n"
"    float y=p.y+.27f*p.x;\n"
"    float bend=sin(4.8f*x+.64f*q.x+.32f*a.y);\n"
"    float shore=.161f+.114f*bend+.036f*cos(9.4f*x+.47f*b.z)+.026f*q.y;\n"
"    float depth=shore-y;\n"
"    float px=max(.00038f,1.9f/size.y);\n"
"    float swell=.014f*sin(19.f*x+2.13f*q.z)+.004f*cos(39.f*x-1.16f*b.y);\n"
"    float foamD=depth+swell+.036f*q.w;\n"
"    float shelf=smoothstep(-.046f,.62f,depth+.028f*sin(15.f*x-5.f*y+a.z));\n"
"    float3 abyss=float3(.002f,.044f,.109f);\n"
"    float3 pool=float3(.012f,.352f,.376f);\n"
"    float3 surf=float3(.353f,.786f,.642f);\n"
"    float3 ivory=float3(.994f,.857f,.612f);\n"
"    float3 beach=mix(float3(.523f,.286f,.152f),ivory,.55f+.26f*cos(6.7f*x+.58f*a.x));\n"
"    float wet=sh_lens(13.f*max(-foamD-.024f,0.f));\n"
"    beach*=1.f-.23f*wet;\n"
"    beach+=float3(.047f,.037f,.021f)*cos(55.f*depth+.94f*sin(17.f*x)+c.y);\n"
"    float3 sea=mix(surf,pool,smoothstep(.0f,.45f,shelf));\n"
"    sea=mix(sea,abyss,smoothstep(.28f,1.f,shelf));\n"
"    // Two oblique families of rays, progressively defocused with depth.\n"
"    float2 s=float2(13.1f*x+8.2f*y,-6.3f*x+16.3f*y);\n"
"    s+=float2(.83f*sin(.78f*s.y+1.39f*b.x),.81f*cos(.87f*s.x+.85f*a.w));\n"
"    s+=float2(.32f*cos(1.92f*s.y+1.7f*c.x),.36f*sin(2.1f*s.x+.76f*b.w));\n"
"    float f=sin(s.x+1.3f*q.y)+cos(s.y+.95f*a.z)+.49f*cos(.83f*s.x+.93f*s.y+.7f*q.w);\n"
"    float g=sin(1.68f*s.y-.47f*s.x+.97f*c.y)+cos(1.71f*s.x+.42f*s.y+1.38f*b.z);\n"
"    float aa=max(.063f,.82f*fwidth(f));\n"
"    float bb=max(.09f,.73f*fwidth(g));\n"
"    float rays=sh_lens(f/aa)*(.063f/aa)+.45f*sh_lens(g/bb)*(.09f/bb);\n"
"    float visibility=.11f+.89f*sh_lens((depth-.136f)*5.5f);\n"
"    sea+=float3(.52f,.981f,.81f)*(.22f*rays+.024f*f)*visibility;\n"
"    sea+=float3(.023f,.091f,.085f)*sh_lens(7.f*(x-.061f-.19f*sin(3.2f*y+.71f*q.z)));\n"
"    float fringe=sin(92.f*x+.97f*sin(70.f*y+1.1f*b.y)+1.3f*c.x);\n"
"    float wave=foamD+.007f*f+.003f*fringe;\n"
"    float spread=max(.003f,px);\n"
"    float3 col=mix(beach,sea,smoothstep(-.011f-px,.014f+px,wave));\n"
"    float3 foam=float3(.93f,.997f,.93f);\n"
"    float lace=sh_lens((wave-.006f)/spread)+.38f*sh_lens((wave-.025f-.005f*g)/spread);\n"
"    lace+=.47f*sh_lens((wave-.091f+.017f*f-.024f*a.x)/(.005f+px));\n"
"    lace+=.22f*sh_lens(wave*30.f)*(1.f+fringe)*(.59f+.41f*sin(166.f*wave+g));\n"
"    col=mix(col,foam,min(.92f,lace));\n"
"    col+=foam*.044f*sh_lens(9.f*(foamD-.034f));\n"
"    return max(col,float3(.0f))*(.91f+.09f*sh_lens(.93f*p.x));\n"
"}\n"
"float3 av_art(int style, float2 uv, float2 size, float pan, float4 q, float4 a, float4 b, float2 c) {\n"
"    if(style==0) return .66f*pow(max(veil_art(uv,size,pan,q,a,b,c),float3(0.f)),float3(1.81f));\n"
"    if(style==1) return ink_relief(uv,size,pan,q,a,b,c);\n"
"    if(style==2) return selene_art(uv,size,pan,q,a,b,c);\n"
"    if(style==3) return strata_art(uv,size,pan,q,a,b,c);\n"
"    if(style==4) return aurora_art(uv,size,pan,q,a,b,c);\n"
"    if(style==5) return porcelain_art(uv,size,pan,q,a,b,c);\n"
"    if(style==6) return aria_art(uv,size,pan,q,a,b,c);\n"
"    return shoal_art(uv,size,pan,q,a,b,c);\n"
"}\n"
"struct Inputs {\n"
"    float4 q, a, b, c;\n"
"    float2 size;\n"
"    uint style;\n"
"    uint pad;\n"
"};\n"
"struct Vertex {float4 pos [[position]]; float2 uv;};\n"
"vertex Vertex fullscreen(uint n [[vertex_id]]) {\n"
"    float2 uv=float2((n<<1u)&2u,n&2u);\n"
"    return {float4(uv*float2(2,-2)+float2(-1,1),0,1),uv};\n"
"}\n"
"fragment half4 material(Vertex v [[stage_in]], constant Inputs &u [[buffer(0)]]) {\n"
"    float3 col=av_art(int(u.style),v.uv,u.size,0.0f,u.q,u.a,u.b,u.c.xy);\n"
"    return half4(half3(col),1.0h);\n"
"}\n"
"fragment float4 finishArt(Vertex v [[stage_in]], constant Inputs &u [[buffer(0)]],\n"
"                          texture2d<half> field [[texture(0)]],texture2d<float> plate [[texture(1)]]) {\n"
"    constexpr sampler up(coord::normalized, address::clamp_to_edge, filter::linear);\n"
"    constexpr sampler tile(coord::normalized, address::repeat, filter::linear);\n"
"    float3 light=float3(field.sample(up,v.uv).rgb);\n"
"    if(u.style!=1) {\n"
"        float d=fract(52.982f*fract(dot(floor(v.uv*u.size),float2(.06711056f,.00583715f))))-.5f;\n"
"        light+=d*(.001f+.014f*light);\n"
"    }\n"
"    float delta=plate.sample(tile,v.uv*4.0f).r-128.0f/255.0f;\n"
"    float3 gain=min(float3(.0045f)+.055f*light,3.0f*light);\n"
"    return float4(saturate(light+delta*(u.style==1?1.8f:2.1f)*gain),1.0f);\n"
"}\n"
;
static const unsigned char grain[128*128] = {
128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,128,116,116,134,170,164,122,80,128,164,188,176,128,86,74,80,
128,92,68,80,128,170,182,176,128,164,188,176,128,86,74,80,128,140,140,122,86,92,134,176,128,92,68,80,128,170,182,176,
128,116,116,134,170,164,122,80,128,116,116,134,170,164,122,80,128,164,188,176,128,86,74,80,128,116,116,134,170,164,122,80,
128,116,116,134,170,164,122,80,128,164,188,176,128,86,74,80,128,92,68,80,128,170,182,176,128,164,188,176,128,86,74,80,
116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,140,128,122,140,158,146,116,74,92,128,164,164,134,116,116,122,
164,128,92,92,122,140,140,134,92,128,164,164,134,116,116,122,116,128,134,116,98,110,140,182,164,128,92,92,122,140,140,134,
140,128,122,140,158,146,116,74,140,128,122,140,158,146,116,74,92,128,164,164,134,116,116,122,140,128,122,140,158,146,116,74,
140,128,122,140,158,146,116,74,92,128,164,164,134,116,116,122,164,128,92,92,122,140,140,134,92,128,164,164,134,116,116,122,
116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,140,134,128,134,146,140,116,86,68,92,128,140,140,140,146,164,
188,164,128,116,116,116,110,92,68,92,128,140,140,140,146,164,116,122,128,122,110,116,140,170,188,164,128,116,116,116,110,92,
140,134,128,134,146,140,116,86,140,134,128,134,146,140,116,86,68,92,128,140,140,140,146,164,140,134,128,134,146,140,116,86,
140,134,128,134,146,140,116,86,68,92,128,140,140,140,146,164,188,164,128,116,116,116,110,92,68,92,128,140,140,140,146,164,
134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,122,116,122,128,134,140,134,128,80,92,116,128,134,146,158,170,
176,164,140,128,122,110,98,86,80,92,116,128,134,146,158,170,134,140,134,128,122,116,122,128,176,164,140,128,122,110,98,86,
122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,80,92,116,128,134,146,158,170,122,116,122,128,134,140,134,128,
122,116,122,128,134,140,134,128,80,92,116,128,134,146,158,170,176,164,140,128,122,110,98,86,80,92,116,128,134,146,158,170,
170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,86,98,110,122,128,140,164,176,128,122,116,122,128,134,140,134,
128,134,140,134,128,122,116,122,128,122,116,122,128,134,140,134,170,158,146,134,128,116,92,80,128,134,140,134,128,122,116,122,
86,98,110,122,128,140,164,176,86,98,110,122,128,140,164,176,128,122,116,122,128,134,140,134,86,98,110,122,128,140,164,176,
86,98,110,122,128,140,164,176,128,122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,128,122,116,122,128,134,140,134,
164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,92,110,116,116,116,128,164,188,170,140,116,110,122,128,122,116,
86,116,140,146,134,128,134,140,170,140,116,110,122,128,122,116,164,146,140,140,140,128,92,68,86,116,140,146,134,128,134,140,
92,110,116,116,116,128,164,188,92,110,116,116,116,128,164,188,170,140,116,110,122,128,122,116,92,110,116,116,116,128,164,188,
92,110,116,116,116,128,164,188,170,140,116,110,122,128,122,116,86,116,140,146,134,128,134,140,170,140,116,110,122,128,122,116,
122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,134,140,140,122,92,92,128,164,182,140,110,98,116,134,128,116,
74,116,146,158,140,122,128,140,182,140,110,98,116,134,128,116,122,116,116,134,164,164,128,92,74,116,146,158,140,122,128,140,
134,140,140,122,92,92,128,164,134,140,140,122,92,92,128,164,182,140,110,98,116,134,128,116,134,140,140,122,92,92,128,164,
134,140,140,122,92,92,128,164,182,140,110,98,116,134,128,116,74,116,146,158,140,122,128,140,182,140,110,98,116,134,128,116,
80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,176,182,170,128,80,68,92,128,176,134,92,86,122,140,140,128,
80,122,164,170,134,116,116,128,176,134,92,86,122,140,140,128,80,74,86,128,176,188,164,128,80,122,164,170,134,116,116,128,
176,182,170,128,80,68,92,128,176,182,170,128,80,68,92,128,176,134,92,86,122,140,140,128,176,182,170,128,80,68,92,128,
176,182,170,128,80,68,92,128,176,134,92,86,122,140,140,128,80,122,164,170,134,116,116,128,176,134,92,86,122,140,140,128,
128,92,68,80,128,170,182,176,128,92,68,80,128,170,182,176,128,92,68,80,128,170,182,176,128,92,68,80,128,170,182,176,
128,140,140,122,86,92,134,176,128,164,188,176,128,86,74,80,128,164,188,176,128,86,74,80,128,164,188,176,128,86,74,80,
128,164,188,176,128,86,74,80,128,92,68,80,128,170,182,176,128,92,68,80,128,170,182,176,128,140,140,122,86,92,134,176,
128,140,140,122,86,92,134,176,128,164,188,176,128,86,74,80,128,92,68,80,128,170,182,176,128,164,188,176,128,86,74,80,
164,128,92,92,122,140,140,134,164,128,92,92,122,140,140,134,164,128,92,92,122,140,140,134,164,128,92,92,122,140,140,134,
116,128,134,116,98,110,140,182,92,128,164,164,134,116,116,122,92,128,164,164,134,116,116,122,92,128,164,164,134,116,116,122,
92,128,164,164,134,116,116,122,164,128,92,92,122,140,140,134,164,128,92,92,122,140,140,134,116,128,134,116,98,110,140,182,
116,128,134,116,98,110,140,182,92,128,164,164,134,116,116,122,164,128,92,92,122,140,140,134,92,128,164,164,134,116,116,122,
188,164,128,116,116,116,110,92,188,164,128,116,116,116,110,92,188,164,128,116,116,116,110,92,188,164,128,116,116,116,110,92,
116,122,128,122,110,116,140,170,68,92,128,140,140,140,146,164,68,92,128,140,140,140,146,164,68,92,128,140,140,140,146,164,
68,92,128,140,140,140,146,164,188,164,128,116,116,116,110,92,188,164,128,116,116,116,110,92,116,122,128,122,110,116,140,170,
116,122,128,122,110,116,140,170,68,92,128,140,140,140,146,164,188,164,128,116,116,116,110,92,68,92,128,140,140,140,146,164,
176,164,140,128,122,110,98,86,176,164,140,128,122,110,98,86,176,164,140,128,122,110,98,86,176,164,140,128,122,110,98,86,
134,140,134,128,122,116,122,128,80,92,116,128,134,146,158,170,80,92,116,128,134,146,158,170,80,92,116,128,134,146,158,170,
80,92,116,128,134,146,158,170,176,164,140,128,122,110,98,86,176,164,140,128,122,110,98,86,134,140,134,128,122,116,122,128,
134,140,134,128,122,116,122,128,80,92,116,128,134,146,158,170,176,164,140,128,122,110,98,86,80,92,116,128,134,146,158,170,
128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,
170,158,146,134,128,116,92,80,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,
128,122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,170,158,146,134,128,116,92,80,
170,158,146,134,128,116,92,80,128,122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,128,122,116,122,128,134,140,134,
86,116,140,146,134,128,134,140,86,116,140,146,134,128,134,140,86,116,140,146,134,128,134,140,86,116,140,146,134,128,134,140,
164,146,140,140,140,128,92,68,170,140,116,110,122,128,122,116,170,140,116,110,122,128,122,116,170,140,116,110,122,128,122,116,
170,140,116,110,122,128,122,116,86,116,140,146,134,128,134,140,86,116,140,146,134,128,134,140,164,146,140,140,140,128,92,68,
164,146,140,140,140,128,92,68,170,140,116,110,122,128,122,116,86,116,140,146,134,128,134,140,170,140,116,110,122,128,122,116,
74,116,146,158,140,122,128,140,74,116,146,158,140,122,128,140,74,116,146,158,140,122,128,140,74,116,146,158,140,122,128,140,
122,116,116,134,164,164,128,92,182,140,110,98,116,134,128,116,182,140,110,98,116,134,128,116,182,140,110,98,116,134,128,116,
182,140,110,98,116,134,128,116,74,116,146,158,140,122,128,140,74,116,146,158,140,122,128,140,122,116,116,134,164,164,128,92,
122,116,116,134,164,164,128,92,182,140,110,98,116,134,128,116,74,116,146,158,140,122,128,140,182,140,110,98,116,134,128,116,
80,122,164,170,134,116,116,128,80,122,164,170,134,116,116,128,80,122,164,170,134,116,116,128,80,122,164,170,134,116,116,128,
80,74,86,128,176,188,164,128,176,134,92,86,122,140,140,128,176,134,92,86,122,140,140,128,176,134,92,86,122,140,140,128,
176,134,92,86,122,140,140,128,80,122,164,170,134,116,116,128,80,122,164,170,134,116,116,128,80,74,86,128,176,188,164,128,
80,74,86,128,176,188,164,128,176,134,92,86,122,140,140,128,80,122,164,170,134,116,116,128,176,134,92,86,122,140,140,128,
128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,128,164,188,176,128,86,74,80,128,140,140,122,86,92,134,176,
128,140,140,122,86,92,134,176,128,164,188,176,128,86,74,80,128,164,188,176,128,86,74,80,128,140,140,122,86,92,134,176,
128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,128,92,68,80,128,170,182,176,128,116,116,134,170,164,122,80,
128,140,140,122,86,92,134,176,128,164,188,176,128,86,74,80,128,164,188,176,128,86,74,80,128,164,188,176,128,86,74,80,
116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,92,128,164,164,134,116,116,122,116,128,134,116,98,110,140,182,
116,128,134,116,98,110,140,182,92,128,164,164,134,116,116,122,92,128,164,164,134,116,116,122,116,128,134,116,98,110,140,182,
116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,164,128,92,92,122,140,140,134,140,128,122,140,158,146,116,74,
116,128,134,116,98,110,140,182,92,128,164,164,134,116,116,122,92,128,164,164,134,116,116,122,92,128,164,164,134,116,116,122,
116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,68,92,128,140,140,140,146,164,116,122,128,122,110,116,140,170,
116,122,128,122,110,116,140,170,68,92,128,140,140,140,146,164,68,92,128,140,140,140,146,164,116,122,128,122,110,116,140,170,
116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,188,164,128,116,116,116,110,92,140,134,128,134,146,140,116,86,
116,122,128,122,110,116,140,170,68,92,128,140,140,140,146,164,68,92,128,140,140,140,146,164,68,92,128,140,140,140,146,164,
134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,80,92,116,128,134,146,158,170,134,140,134,128,122,116,122,128,
134,140,134,128,122,116,122,128,80,92,116,128,134,146,158,170,80,92,116,128,134,146,158,170,134,140,134,128,122,116,122,128,
134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,176,164,140,128,122,110,98,86,122,116,122,128,134,140,134,128,
134,140,134,128,122,116,122,128,80,92,116,128,134,146,158,170,80,92,116,128,134,146,158,170,80,92,116,128,134,146,158,170,
170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,128,122,116,122,128,134,140,134,170,158,146,134,128,116,92,80,
170,158,146,134,128,116,92,80,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,170,158,146,134,128,116,92,80,
170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,128,134,140,134,128,122,116,122,86,98,110,122,128,140,164,176,
170,158,146,134,128,116,92,80,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,
164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,170,140,116,110,122,128,122,116,164,146,140,140,140,128,92,68,
164,146,140,140,140,128,92,68,170,140,116,110,122,128,122,116,170,140,116,110,122,128,122,116,164,146,140,140,140,128,92,68,
164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,86,116,140,146,134,128,134,140,92,110,116,116,116,128,164,188,
164,146,140,140,140,128,92,68,170,140,116,110,122,128,122,116,170,140,116,110,122,128,122,116,170,140,116,110,122,128,122,116,
122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,182,140,110,98,116,134,128,116,122,116,116,134,164,164,128,92,
122,116,116,134,164,164,128,92,182,140,110,98,116,134,128,116,182,140,110,98,116,134,128,116,122,116,116,134,164,164,128,92,
122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,74,116,146,158,140,122,128,140,134,140,140,122,92,92,128,164,
122,116,116,134,164,164,128,92,182,140,110,98,116,134,128,116,182,140,110,98,116,134,128,116,182,140,110,98,116,134,128,116,
80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,176,134,92,86,122,140,140,128,80,74,86,128,176,188,164,128,
80,74,86,128,176,188,164,128,176,134,92,86,122,140,140,128,176,134,92,86,122,140,140,128,80,74,86,128,176,188,164,128,
80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,80,122,164,170,134,116,116,128,176,182,170,128,80,68,92,128,
80,74,86,128,176,188,164,128,176,134,92,86,122,140,140,128,176,134,92,86,122,140,140,128,176,134,92,86,122,140,140,128,
128,164,188,176,128,86,74,80,128,116,116,134,170,164,122,80,128,140,140,122,86,92,134,176,128,92,68,80,128,170,182,176,
128,116,116,134,170,164,122,80,128,116,116,134,170,164,122,80,128,116,116,134,170,164,122,80,128,164,188,176,128,86,74,80,
128,92,68,80,128,170,182,176,128,116,116,134,170,164,122,80,128,140,140,122,86,92,134,176,128,164,188,176,128,86,74,80,
128,116,116,134,170,164,122,80,128,92,68,80,128,170,182,176,128,116,116,134,170,164,122,80,128,116,116,134,170,164,122,80,
92,128,164,164,134,116,116,122,140,128,122,140,158,146,116,74,116,128,134,116,98,110,140,182,164,128,92,92,122,140,140,134,
140,128,122,140,158,146,116,74,140,128,122,140,158,146,116,74,140,128,122,140,158,146,116,74,92,128,164,164,134,116,116,122,
164,128,92,92,122,140,140,134,140,128,122,140,158,146,116,74,116,128,134,116,98,110,140,182,92,128,164,164,134,116,116,122,
140,128,122,140,158,146,116,74,164,128,92,92,122,140,140,134,140,128,122,140,158,146,116,74,140,128,122,140,158,146,116,74,
68,92,128,140,140,140,146,164,140,134,128,134,146,140,116,86,116,122,128,122,110,116,140,170,188,164,128,116,116,116,110,92,
140,134,128,134,146,140,116,86,140,134,128,134,146,140,116,86,140,134,128,134,146,140,116,86,68,92,128,140,140,140,146,164,
188,164,128,116,116,116,110,92,140,134,128,134,146,140,116,86,116,122,128,122,110,116,140,170,68,92,128,140,140,140,146,164,
140,134,128,134,146,140,116,86,188,164,128,116,116,116,110,92,140,134,128,134,146,140,116,86,140,134,128,134,146,140,116,86,
80,92,116,128,134,146,158,170,122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,128,176,164,140,128,122,110,98,86,
122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,80,92,116,128,134,146,158,170,
176,164,140,128,122,110,98,86,122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,128,80,92,116,128,134,146,158,170,
122,116,122,128,134,140,134,128,176,164,140,128,122,110,98,86,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,
128,122,116,122,128,134,140,134,86,98,110,122,128,140,164,176,170,158,146,134,128,116,92,80,128,134,140,134,128,122,116,122,
86,98,110,122,128,140,164,176,86,98,110,122,128,140,164,176,86,98,110,122,128,140,164,176,128,122,116,122,128,134,140,134,
128,134,140,134,128,122,116,122,86,98,110,122,128,140,164,176,170,158,146,134,128,116,92,80,128,122,116,122,128,134,140,134,
86,98,110,122,128,140,164,176,128,134,140,134,128,122,116,122,86,98,110,122,128,140,164,176,86,98,110,122,128,140,164,176,
170,140,116,110,122,128,122,116,92,110,116,116,116,128,164,188,164,146,140,140,140,128,92,68,86,116,140,146,134,128,134,140,
92,110,116,116,116,128,164,188,92,110,116,116,116,128,164,188,92,110,116,116,116,128,164,188,170,140,116,110,122,128,122,116,
86,116,140,146,134,128,134,140,92,110,116,116,116,128,164,188,164,146,140,140,140,128,92,68,170,140,116,110,122,128,122,116,
92,110,116,116,116,128,164,188,86,116,140,146,134,128,134,140,92,110,116,116,116,128,164,188,92,110,116,116,116,128,164,188,
182,140,110,98,116,134,128,116,134,140,140,122,92,92,128,164,122,116,116,134,164,164,128,92,74,116,146,158,140,122,128,140,
134,140,140,122,92,92,128,164,134,140,140,122,92,92,128,164,134,140,140,122,92,92,128,164,182,140,110,98,116,134,128,116,
74,116,146,158,140,122,128,140,134,140,140,122,92,92,128,164,122,116,116,134,164,164,128,92,182,140,110,98,116,134,128,116,
134,140,140,122,92,92,128,164,74,116,146,158,140,122,128,140,134,140,140,122,92,92,128,164,134,140,140,122,92,92,128,164,
176,134,92,86,122,140,140,128,176,182,170,128,80,68,92,128,80,74,86,128,176,188,164,128,80,122,164,170,134,116,116,128,
176,182,170,128,80,68,92,128,176,182,170,128,80,68,92,128,176,182,170,128,80,68,92,128,176,134,92,86,122,140,140,128,
80,122,164,170,134,116,116,128,176,182,170,128,80,68,92,128,80,74,86,128,176,188,164,128,176,134,92,86,122,140,140,128,
176,182,170,128,80,68,92,128,80,122,164,170,134,116,116,128,176,182,170,128,80,68,92,128,176,182,170,128,80,68,92,128,
128,164,188,176,128,86,74,80,128,92,68,80,128,170,182,176,128,140,140,122,86,92,134,176,128,92,68,80,128,170,182,176,
128,140,140,122,86,92,134,176,128,164,188,176,128,86,74,80,128,140,140,122,86,92,134,176,128,164,188,176,128,86,74,80,
128,116,116,134,170,164,122,80,128,116,116,134,170,164,122,80,128,92,68,80,128,170,182,176,128,92,68,80,128,170,182,176,
128,164,188,176,128,86,74,80,128,116,116,134,170,164,122,80,128,92,68,80,128,170,182,176,128,140,140,122,86,92,134,176,
92,128,164,164,134,116,116,122,164,128,92,92,122,140,140,134,116,128,134,116,98,110,140,182,164,128,92,92,122,140,140,134,
116,128,134,116,98,110,140,182,92,128,164,164,134,116,116,122,116,128,134,116,98,110,140,182,92,128,164,164,134,116,116,122,
140,128,122,140,158,146,116,74,140,128,122,140,158,146,116,74,164,128,92,92,122,140,140,134,164,128,92,92,122,140,140,134,
92,128,164,164,134,116,116,122,140,128,122,140,158,146,116,74,164,128,92,92,122,140,140,134,116,128,134,116,98,110,140,182,
68,92,128,140,140,140,146,164,188,164,128,116,116,116,110,92,116,122,128,122,110,116,140,170,188,164,128,116,116,116,110,92,
116,122,128,122,110,116,140,170,68,92,128,140,140,140,146,164,116,122,128,122,110,116,140,170,68,92,128,140,140,140,146,164,
140,134,128,134,146,140,116,86,140,134,128,134,146,140,116,86,188,164,128,116,116,116,110,92,188,164,128,116,116,116,110,92,
68,92,128,140,140,140,146,164,140,134,128,134,146,140,116,86,188,164,128,116,116,116,110,92,116,122,128,122,110,116,140,170,
80,92,116,128,134,146,158,170,176,164,140,128,122,110,98,86,134,140,134,128,122,116,122,128,176,164,140,128,122,110,98,86,
134,140,134,128,122,116,122,128,80,92,116,128,134,146,158,170,134,140,134,128,122,116,122,128,80,92,116,128,134,146,158,170,
122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,176,164,140,128,122,110,98,86,176,164,140,128,122,110,98,86,
80,92,116,128,134,146,158,170,122,116,122,128,134,140,134,128,176,164,140,128,122,110,98,86,134,140,134,128,122,116,122,128,
128,122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,170,158,146,134,128,116,92,80,128,134,140,134,128,122,116,122,
170,158,146,134,128,116,92,80,128,122,116,122,128,134,140,134,170,158,146,134,128,116,92,80,128,122,116,122,128,134,140,134,
86,98,110,122,128,140,164,176,86,98,110,122,128,140,164,176,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,
128,122,116,122,128,134,140,134,86,98,110,122,128,140,164,176,128,134,140,134,128,122,116,122,170,158,146,134,128,116,92,80,
170,140,116,110,122,128,122,116,86,116,140,146,134,128,134,140,164,146,140,140,140,128,92,68,86,116,140,146,134,128,134,140,
164,146,140,140,140,128,92,68,170,140,116,110,122,128,122,116,164,146,140,140,140,128,92,68,170,140,116,110,122,128,122,116,
92,110,116,116,116,128,164,188,92,110,116,116,116,128,164,188,86,116,140,146,134,128,134,140,86,116,140,146,134,128,134,140,
170,140,116,110,122,128,122,116,92,110,116,116,116,128,164,188,86,116,140,146,134,128,134,140,164,146,140,140,140,128,92,68,
182,140,110,98,116,134,128,116,74,116,146,158,140,122,128,140,122,116,116,134,164,164,128,92,74,116,146,158,140,122,128,140,
122,116,116,134,164,164,128,92,182,140,110,98,116,134,128,116,122,116,116,134,164,164,128,92,182,140,110,98,116,134,128,116,
134,140,140,122,92,92,128,164,134,140,140,122,92,92,128,164,74,116,146,158,140,122,128,140,74,116,146,158,140,122,128,140,
182,140,110,98,116,134,128,116,134,140,140,122,92,92,128,164,74,116,146,158,140,122,128,140,122,116,116,134,164,164,128,92,
176,134,92,86,122,140,140,128,80,122,164,170,134,116,116,128,80,74,86,128,176,188,164,128,80,122,164,170,134,116,116,128,
80,74,86,128,176,188,164,128,176,134,92,86,122,140,140,128,80,74,86,128,176,188,164,128,176,134,92,86,122,140,140,128,
176,182,170,128,80,68,92,128,176,182,170,128,80,68,92,128,80,122,164,170,134,116,116,128,80,122,164,170,134,116,116,128,
176,134,92,86,122,140,140,128,176,182,170,128,80,68,92,128,80,122,164,170,134,116,116,128,80,74,86,128,176,188,164,128,
128,140,140,122,86,92,134,176,128,116,116,134,170,164,122,80,128,164,188,176,128,86,74,80,128,116,116,134,170,164,122,80,
128,140,140,122,86,92,134,176,128,116,116,134,170,164,122,80,128,140,140,122,86,92,134,176,128,92,68,80,128,170,182,176,
128,116,116,134,170,164,122,80,128,164,188,176,128,86,74,80,128,116,116,134,170,164,122,80,128,116,116,134,170,164,122,80,
128,116,116,134,170,164,122,80,128,164,188,176,128,86,74,80,128,164,188,176,128,86,74,80,128,164,188,176,128,86,74,80,
116,128,134,116,98,110,140,182,140,128,122,140,158,146,116,74,92,128,164,164,134,116,116,122,140,128,122,140,158,146,116,74,
116,128,134,116,98,110,140,182,140,128,122,140,158,146,116,74,116,128,134,116,98,110,140,182,164,128,92,92,122,140,140,134,
140,128,122,140,158,146,116,74,92,128,164,164,134,116,116,122,140,128,122,140,158,146,116,74,140,128,122,140,158,146,116,74,
140,128,122,140,158,146,116,74,92,128,164,164,134,116,116,122,92,128,164,164,134,116,116,122,92,128,164,164,134,116,116,122,
116,122,128,122,110,116,140,170,140,134,128,134,146,140,116,86,68,92,128,140,140,140,146,164,140,134,128,134,146,140,116,86,
116,122,128,122,110,116,140,170,140,134,128,134,146,140,116,86,116,122,128,122,110,116,140,170,188,164,128,116,116,116,110,92,
140,134,128,134,146,140,116,86,68,92,128,140,140,140,146,164,140,134,128,134,146,140,116,86,140,134,128,134,146,140,116,86,
140,134,128,134,146,140,116,86,68,92,128,140,140,140,146,164,68,92,128,140,140,140,146,164,68,92,128,140,140,140,146,164,
134,140,134,128,122,116,122,128,122,116,122,128,134,140,134,128,80,92,116,128,134,146,158,170,122,116,122,128,134,140,134,128,
134,140,134,128,122,116,122,128,122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,128,176,164,140,128,122,110,98,86,
122,116,122,128,134,140,134,128,80,92,116,128,134,146,158,170,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,
122,116,122,128,134,140,134,128,80,92,116,128,134,146,158,170,80,92,116,128,134,146,158,170,80,92,116,128,134,146,158,170,
170,158,146,134,128,116,92,80,86,98,110,122,128,140,164,176,128,122,116,122,128,134,140,134,86,98,110,122,128,140,164,176,
170,158,146,134,128,116,92,80,86,98,110,122,128,140,164,176,170,158,146,134,128,116,92,80,128,134,140,134,128,122,116,122,
86,98,110,122,128,140,164,176,128,122,116,122,128,134,140,134,86,98,110,122,128,140,164,176,86,98,110,122,128,140,164,176,
86,98,110,122,128,140,164,176,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,
164,146,140,140,140,128,92,68,92,110,116,116,116,128,164,188,170,140,116,110,122,128,122,116,92,110,116,116,116,128,164,188,
164,146,140,140,140,128,92,68,92,110,116,116,116,128,164,188,164,146,140,140,140,128,92,68,86,116,140,146,134,128,134,140,
92,110,116,116,116,128,164,188,170,140,116,110,122,128,122,116,92,110,116,116,116,128,164,188,92,110,116,116,116,128,164,188,
92,110,116,116,116,128,164,188,170,140,116,110,122,128,122,116,170,140,116,110,122,128,122,116,170,140,116,110,122,128,122,116,
122,116,116,134,164,164,128,92,134,140,140,122,92,92,128,164,182,140,110,98,116,134,128,116,134,140,140,122,92,92,128,164,
122,116,116,134,164,164,128,92,134,140,140,122,92,92,128,164,122,116,116,134,164,164,128,92,74,116,146,158,140,122,128,140,
134,140,140,122,92,92,128,164,182,140,110,98,116,134,128,116,134,140,140,122,92,92,128,164,134,140,140,122,92,92,128,164,
134,140,140,122,92,92,128,164,182,140,110,98,116,134,128,116,182,140,110,98,116,134,128,116,182,140,110,98,116,134,128,116,
80,74,86,128,176,188,164,128,176,182,170,128,80,68,92,128,176,134,92,86,122,140,140,128,176,182,170,128,80,68,92,128,
80,74,86,128,176,188,164,128,176,182,170,128,80,68,92,128,80,74,86,128,176,188,164,128,80,122,164,170,134,116,116,128,
176,182,170,128,80,68,92,128,176,134,92,86,122,140,140,128,176,182,170,128,80,68,92,128,176,182,170,128,80,68,92,128,
176,182,170,128,80,68,92,128,176,134,92,86,122,140,140,128,176,134,92,86,122,140,140,128,176,134,92,86,122,140,140,128,
128,116,116,134,170,164,122,80,128,92,68,80,128,170,182,176,128,164,188,176,128,86,74,80,128,164,188,176,128,86,74,80,
128,140,140,122,86,92,134,176,128,92,68,80,128,170,182,176,128,92,68,80,128,170,182,176,128,92,68,80,128,170,182,176,
128,140,140,122,86,92,134,176,128,116,116,134,170,164,122,80,128,116,116,134,170,164,122,80,128,140,140,122,86,92,134,176,
128,116,116,134,170,164,122,80,128,164,188,176,128,86,74,80,128,140,140,122,86,92,134,176,128,92,68,80,128,170,182,176,
140,128,122,140,158,146,116,74,164,128,92,92,122,140,140,134,92,128,164,164,134,116,116,122,92,128,164,164,134,116,116,122,
116,128,134,116,98,110,140,182,164,128,92,92,122,140,140,134,164,128,92,92,122,140,140,134,164,128,92,92,122,140,140,134,
116,128,134,116,98,110,140,182,140,128,122,140,158,146,116,74,140,128,122,140,158,146,116,74,116,128,134,116,98,110,140,182,
140,128,122,140,158,146,116,74,92,128,164,164,134,116,116,122,116,128,134,116,98,110,140,182,164,128,92,92,122,140,140,134,
140,134,128,134,146,140,116,86,188,164,128,116,116,116,110,92,68,92,128,140,140,140,146,164,68,92,128,140,140,140,146,164,
116,122,128,122,110,116,140,170,188,164,128,116,116,116,110,92,188,164,128,116,116,116,110,92,188,164,128,116,116,116,110,92,
116,122,128,122,110,116,140,170,140,134,128,134,146,140,116,86,140,134,128,134,146,140,116,86,116,122,128,122,110,116,140,170,
140,134,128,134,146,140,116,86,68,92,128,140,140,140,146,164,116,122,128,122,110,116,140,170,188,164,128,116,116,116,110,92,
122,116,122,128,134,140,134,128,176,164,140,128,122,110,98,86,80,92,116,128,134,146,158,170,80,92,116,128,134,146,158,170,
134,140,134,128,122,116,122,128,176,164,140,128,122,110,98,86,176,164,140,128,122,110,98,86,176,164,140,128,122,110,98,86,
134,140,134,128,122,116,122,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,128,
122,116,122,128,134,140,134,128,80,92,116,128,134,146,158,170,134,140,134,128,122,116,122,128,176,164,140,128,122,110,98,86,
86,98,110,122,128,140,164,176,128,134,140,134,128,122,116,122,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,
170,158,146,134,128,116,92,80,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,
170,158,146,134,128,116,92,80,86,98,110,122,128,140,164,176,86,98,110,122,128,140,164,176,170,158,146,134,128,116,92,80,
86,98,110,122,128,140,164,176,128,122,116,122,128,134,140,134,170,158,146,134,128,116,92,80,128,134,140,134,128,122,116,122,
92,110,116,116,116,128,164,188,86,116,140,146,134,128,134,140,170,140,116,110,122,128,122,116,170,140,116,110,122,128,122,116,
164,146,140,140,140,128,92,68,86,116,140,146,134,128,134,140,86,116,140,146,134,128,134,140,86,116,140,146,134,128,134,140,
164,146,140,140,140,128,92,68,92,110,116,116,116,128,164,188,92,110,116,116,116,128,164,188,164,146,140,140,140,128,92,68,
92,110,116,116,116,128,164,188,170,140,116,110,122,128,122,116,164,146,140,140,140,128,92,68,86,116,140,146,134,128,134,140,
134,140,140,122,92,92,128,164,74,116,146,158,140,122,128,140,182,140,110,98,116,134,128,116,182,140,110,98,116,134,128,116,
122,116,116,134,164,164,128,92,74,116,146,158,140,122,128,140,74,116,146,158,140,122,128,140,74,116,146,158,140,122,128,140,
122,116,116,134,164,164,128,92,134,140,140,122,92,92,128,164,134,140,140,122,92,92,128,164,122,116,116,134,164,164,128,92,
134,140,140,122,92,92,128,164,182,140,110,98,116,134,128,116,122,116,116,134,164,164,128,92,74,116,146,158,140,122,128,140,
176,182,170,128,80,68,92,128,80,122,164,170,134,116,116,128,176,134,92,86,122,140,140,128,176,134,92,86,122,140,140,128,
80,74,86,128,176,188,164,128,80,122,164,170,134,116,116,128,80,122,164,170,134,116,116,128,80,122,164,170,134,116,116,128,
80,74,86,128,176,188,164,128,176,182,170,128,80,68,92,128,176,182,170,128,80,68,92,128,80,74,86,128,176,188,164,128,
176,182,170,128,80,68,92,128,176,134,92,86,122,140,140,128,80,74,86,128,176,188,164,128,80,122,164,170,134,116,116,128,
128,164,188,176,128,86,74,80,128,140,140,122,86,92,134,176,128,116,116,134,170,164,122,80,128,116,116,134,170,164,122,80,
128,92,68,80,128,170,182,176,128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,
128,164,188,176,128,86,74,80,128,92,68,80,128,170,182,176,128,116,116,134,170,164,122,80,128,164,188,176,128,86,74,80,
128,116,116,134,170,164,122,80,128,164,188,176,128,86,74,80,128,164,188,176,128,86,74,80,128,92,68,80,128,170,182,176,
92,128,164,164,134,116,116,122,116,128,134,116,98,110,140,182,140,128,122,140,158,146,116,74,140,128,122,140,158,146,116,74,
164,128,92,92,122,140,140,134,116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,
92,128,164,164,134,116,116,122,164,128,92,92,122,140,140,134,140,128,122,140,158,146,116,74,92,128,164,164,134,116,116,122,
140,128,122,140,158,146,116,74,92,128,164,164,134,116,116,122,92,128,164,164,134,116,116,122,164,128,92,92,122,140,140,134,
68,92,128,140,140,140,146,164,116,122,128,122,110,116,140,170,140,134,128,134,146,140,116,86,140,134,128,134,146,140,116,86,
188,164,128,116,116,116,110,92,116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,
68,92,128,140,140,140,146,164,188,164,128,116,116,116,110,92,140,134,128,134,146,140,116,86,68,92,128,140,140,140,146,164,
140,134,128,134,146,140,116,86,68,92,128,140,140,140,146,164,68,92,128,140,140,140,146,164,188,164,128,116,116,116,110,92,
80,92,116,128,134,146,158,170,134,140,134,128,122,116,122,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,
176,164,140,128,122,110,98,86,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,
80,92,116,128,134,146,158,170,176,164,140,128,122,110,98,86,122,116,122,128,134,140,134,128,80,92,116,128,134,146,158,170,
122,116,122,128,134,140,134,128,80,92,116,128,134,146,158,170,80,92,116,128,134,146,158,170,176,164,140,128,122,110,98,86,
128,122,116,122,128,134,140,134,170,158,146,134,128,116,92,80,86,98,110,122,128,140,164,176,86,98,110,122,128,140,164,176,
128,134,140,134,128,122,116,122,170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,
128,122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,86,98,110,122,128,140,164,176,128,122,116,122,128,134,140,134,
86,98,110,122,128,140,164,176,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,
170,140,116,110,122,128,122,116,164,146,140,140,140,128,92,68,92,110,116,116,116,128,164,188,92,110,116,116,116,128,164,188,
86,116,140,146,134,128,134,140,164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,
170,140,116,110,122,128,122,116,86,116,140,146,134,128,134,140,92,110,116,116,116,128,164,188,170,140,116,110,122,128,122,116,
92,110,116,116,116,128,164,188,170,140,116,110,122,128,122,116,170,140,116,110,122,128,122,116,86,116,140,146,134,128,134,140,
182,140,110,98,116,134,128,116,122,116,116,134,164,164,128,92,134,140,140,122,92,92,128,164,134,140,140,122,92,92,128,164,
74,116,146,158,140,122,128,140,122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,
182,140,110,98,116,134,128,116,74,116,146,158,140,122,128,140,134,140,140,122,92,92,128,164,182,140,110,98,116,134,128,116,
134,140,140,122,92,92,128,164,182,140,110,98,116,134,128,116,182,140,110,98,116,134,128,116,74,116,146,158,140,122,128,140,
176,134,92,86,122,140,140,128,80,74,86,128,176,188,164,128,176,182,170,128,80,68,92,128,176,182,170,128,80,68,92,128,
80,122,164,170,134,116,116,128,80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,
176,134,92,86,122,140,140,128,80,122,164,170,134,116,116,128,176,182,170,128,80,68,92,128,176,134,92,86,122,140,140,128,
176,182,170,128,80,68,92,128,176,134,92,86,122,140,140,128,176,134,92,86,122,140,140,128,80,122,164,170,134,116,116,128,
128,92,68,80,128,170,182,176,128,140,140,122,86,92,134,176,128,116,116,134,170,164,122,80,128,92,68,80,128,170,182,176,
128,116,116,134,170,164,122,80,128,164,188,176,128,86,74,80,128,164,188,176,128,86,74,80,128,140,140,122,86,92,134,176,
128,92,68,80,128,170,182,176,128,92,68,80,128,170,182,176,128,92,68,80,128,170,182,176,128,140,140,122,86,92,134,176,
128,140,140,122,86,92,134,176,128,92,68,80,128,170,182,176,128,140,140,122,86,92,134,176,128,164,188,176,128,86,74,80,
164,128,92,92,122,140,140,134,116,128,134,116,98,110,140,182,140,128,122,140,158,146,116,74,164,128,92,92,122,140,140,134,
140,128,122,140,158,146,116,74,92,128,164,164,134,116,116,122,92,128,164,164,134,116,116,122,116,128,134,116,98,110,140,182,
164,128,92,92,122,140,140,134,164,128,92,92,122,140,140,134,164,128,92,92,122,140,140,134,116,128,134,116,98,110,140,182,
116,128,134,116,98,110,140,182,164,128,92,92,122,140,140,134,116,128,134,116,98,110,140,182,92,128,164,164,134,116,116,122,
188,164,128,116,116,116,110,92,116,122,128,122,110,116,140,170,140,134,128,134,146,140,116,86,188,164,128,116,116,116,110,92,
140,134,128,134,146,140,116,86,68,92,128,140,140,140,146,164,68,92,128,140,140,140,146,164,116,122,128,122,110,116,140,170,
188,164,128,116,116,116,110,92,188,164,128,116,116,116,110,92,188,164,128,116,116,116,110,92,116,122,128,122,110,116,140,170,
116,122,128,122,110,116,140,170,188,164,128,116,116,116,110,92,116,122,128,122,110,116,140,170,68,92,128,140,140,140,146,164,
176,164,140,128,122,110,98,86,134,140,134,128,122,116,122,128,122,116,122,128,134,140,134,128,176,164,140,128,122,110,98,86,
122,116,122,128,134,140,134,128,80,92,116,128,134,146,158,170,80,92,116,128,134,146,158,170,134,140,134,128,122,116,122,128,
176,164,140,128,122,110,98,86,176,164,140,128,122,110,98,86,176,164,140,128,122,110,98,86,134,140,134,128,122,116,122,128,
134,140,134,128,122,116,122,128,176,164,140,128,122,110,98,86,134,140,134,128,122,116,122,128,80,92,116,128,134,146,158,170,
128,134,140,134,128,122,116,122,170,158,146,134,128,116,92,80,86,98,110,122,128,140,164,176,128,134,140,134,128,122,116,122,
86,98,110,122,128,140,164,176,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,170,158,146,134,128,116,92,80,
128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,170,158,146,134,128,116,92,80,
170,158,146,134,128,116,92,80,128,134,140,134,128,122,116,122,170,158,146,134,128,116,92,80,128,122,116,122,128,134,140,134,
86,116,140,146,134,128,134,140,164,146,140,140,140,128,92,68,92,110,116,116,116,128,164,188,86,116,140,146,134,128,134,140,
92,110,116,116,116,128,164,188,170,140,116,110,122,128,122,116,170,140,116,110,122,128,122,116,164,146,140,140,140,128,92,68,
86,116,140,146,134,128,134,140,86,116,140,146,134,128,134,140,86,116,140,146,134,128,134,140,164,146,140,140,140,128,92,68,
164,146,140,140,140,128,92,68,86,116,140,146,134,128,134,140,164,146,140,140,140,128,92,68,170,140,116,110,122,128,122,116,
74,116,146,158,140,122,128,140,122,116,116,134,164,164,128,92,134,140,140,122,92,92,128,164,74,116,146,158,140,122,128,140,
134,140,140,122,92,92,128,164,182,140,110,98,116,134,128,116,182,140,110,98,116,134,128,116,122,116,116,134,164,164,128,92,
74,116,146,158,140,122,128,140,74,116,146,158,140,122,128,140,74,116,146,158,140,122,128,140,122,116,116,134,164,164,128,92,
122,116,116,134,164,164,128,92,74,116,146,158,140,122,128,140,122,116,116,134,164,164,128,92,182,140,110,98,116,134,128,116,
80,122,164,170,134,116,116,128,80,74,86,128,176,188,164,128,176,182,170,128,80,68,92,128,80,122,164,170,134,116,116,128,
176,182,170,128,80,68,92,128,176,134,92,86,122,140,140,128,176,134,92,86,122,140,140,128,80,74,86,128,176,188,164,128,
80,122,164,170,134,116,116,128,80,122,164,170,134,116,116,128,80,122,164,170,134,116,116,128,80,74,86,128,176,188,164,128,
80,74,86,128,176,188,164,128,80,122,164,170,134,116,116,128,80,74,86,128,176,188,164,128,176,134,92,86,122,140,140,128,
128,140,140,122,86,92,134,176,128,116,116,134,170,164,122,80,128,164,188,176,128,86,74,80,128,92,68,80,128,170,182,176,
128,164,188,176,128,86,74,80,128,116,116,134,170,164,122,80,128,116,116,134,170,164,122,80,128,116,116,134,170,164,122,80,
128,92,68,80,128,170,182,176,128,140,140,122,86,92,134,176,128,92,68,80,128,170,182,176,128,140,140,122,86,92,134,176,
128,164,188,176,128,86,74,80,128,164,188,176,128,86,74,80,128,116,116,134,170,164,122,80,128,140,140,122,86,92,134,176,
116,128,134,116,98,110,140,182,140,128,122,140,158,146,116,74,92,128,164,164,134,116,116,122,164,128,92,92,122,140,140,134,
92,128,164,164,134,116,116,122,140,128,122,140,158,146,116,74,140,128,122,140,158,146,116,74,140,128,122,140,158,146,116,74,
164,128,92,92,122,140,140,134,116,128,134,116,98,110,140,182,164,128,92,92,122,140,140,134,116,128,134,116,98,110,140,182,
92,128,164,164,134,116,116,122,92,128,164,164,134,116,116,122,140,128,122,140,158,146,116,74,116,128,134,116,98,110,140,182,
116,122,128,122,110,116,140,170,140,134,128,134,146,140,116,86,68,92,128,140,140,140,146,164,188,164,128,116,116,116,110,92,
68,92,128,140,140,140,146,164,140,134,128,134,146,140,116,86,140,134,128,134,146,140,116,86,140,134,128,134,146,140,116,86,
188,164,128,116,116,116,110,92,116,122,128,122,110,116,140,170,188,164,128,116,116,116,110,92,116,122,128,122,110,116,140,170,
68,92,128,140,140,140,146,164,68,92,128,140,140,140,146,164,140,134,128,134,146,140,116,86,116,122,128,122,110,116,140,170,
134,140,134,128,122,116,122,128,122,116,122,128,134,140,134,128,80,92,116,128,134,146,158,170,176,164,140,128,122,110,98,86,
80,92,116,128,134,146,158,170,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,
176,164,140,128,122,110,98,86,134,140,134,128,122,116,122,128,176,164,140,128,122,110,98,86,134,140,134,128,122,116,122,128,
80,92,116,128,134,146,158,170,80,92,116,128,134,146,158,170,122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,128,
170,158,146,134,128,116,92,80,86,98,110,122,128,140,164,176,128,122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,
128,122,116,122,128,134,140,134,86,98,110,122,128,140,164,176,86,98,110,122,128,140,164,176,86,98,110,122,128,140,164,176,
128,134,140,134,128,122,116,122,170,158,146,134,128,116,92,80,128,134,140,134,128,122,116,122,170,158,146,134,128,116,92,80,
128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,86,98,110,122,128,140,164,176,170,158,146,134,128,116,92,80,
164,146,140,140,140,128,92,68,92,110,116,116,116,128,164,188,170,140,116,110,122,128,122,116,86,116,140,146,134,128,134,140,
170,140,116,110,122,128,122,116,92,110,116,116,116,128,164,188,92,110,116,116,116,128,164,188,92,110,116,116,116,128,164,188,
86,116,140,146,134,128,134,140,164,146,140,140,140,128,92,68,86,116,140,146,134,128,134,140,164,146,140,140,140,128,92,68,
170,140,116,110,122,128,122,116,170,140,116,110,122,128,122,116,92,110,116,116,116,128,164,188,164,146,140,140,140,128,92,68,
122,116,116,134,164,164,128,92,134,140,140,122,92,92,128,164,182,140,110,98,116,134,128,116,74,116,146,158,140,122,128,140,
182,140,110,98,116,134,128,116,134,140,140,122,92,92,128,164,134,140,140,122,92,92,128,164,134,140,140,122,92,92,128,164,
74,116,146,158,140,122,128,140,122,116,116,134,164,164,128,92,74,116,146,158,140,122,128,140,122,116,116,134,164,164,128,92,
182,140,110,98,116,134,128,116,182,140,110,98,116,134,128,116,134,140,140,122,92,92,128,164,122,116,116,134,164,164,128,92,
80,74,86,128,176,188,164,128,176,182,170,128,80,68,92,128,176,134,92,86,122,140,140,128,80,122,164,170,134,116,116,128,
176,134,92,86,122,140,140,128,176,182,170,128,80,68,92,128,176,182,170,128,80,68,92,128,176,182,170,128,80,68,92,128,
80,122,164,170,134,116,116,128,80,74,86,128,176,188,164,128,80,122,164,170,134,116,116,128,80,74,86,128,176,188,164,128,
176,134,92,86,122,140,140,128,176,134,92,86,122,140,140,128,176,182,170,128,80,68,92,128,80,74,86,128,176,188,164,128,
128,116,116,134,170,164,122,80,128,140,140,122,86,92,134,176,128,92,68,80,128,170,182,176,128,92,68,80,128,170,182,176,
128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,128,164,188,176,128,86,74,80,
128,164,188,176,128,86,74,80,128,92,68,80,128,170,182,176,128,92,68,80,128,170,182,176,128,92,68,80,128,170,182,176,
128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,128,92,68,80,128,170,182,176,128,164,188,176,128,86,74,80,
140,128,122,140,158,146,116,74,116,128,134,116,98,110,140,182,164,128,92,92,122,140,140,134,164,128,92,92,122,140,140,134,
116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,92,128,164,164,134,116,116,122,
92,128,164,164,134,116,116,122,164,128,92,92,122,140,140,134,164,128,92,92,122,140,140,134,164,128,92,92,122,140,140,134,
116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,164,128,92,92,122,140,140,134,92,128,164,164,134,116,116,122,
140,134,128,134,146,140,116,86,116,122,128,122,110,116,140,170,188,164,128,116,116,116,110,92,188,164,128,116,116,116,110,92,
116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,68,92,128,140,140,140,146,164,
68,92,128,140,140,140,146,164,188,164,128,116,116,116,110,92,188,164,128,116,116,116,110,92,188,164,128,116,116,116,110,92,
116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,188,164,128,116,116,116,110,92,68,92,128,140,140,140,146,164,
122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,128,176,164,140,128,122,110,98,86,176,164,140,128,122,110,98,86,
134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,80,92,116,128,134,146,158,170,
80,92,116,128,134,146,158,170,176,164,140,128,122,110,98,86,176,164,140,128,122,110,98,86,176,164,140,128,122,110,98,86,
134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,176,164,140,128,122,110,98,86,80,92,116,128,134,146,158,170,
86,98,110,122,128,140,164,176,170,158,146,134,128,116,92,80,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,
170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,128,122,116,122,128,134,140,134,
128,122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,
170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,128,134,140,134,128,122,116,122,128,122,116,122,128,134,140,134,
92,110,116,116,116,128,164,188,164,146,140,140,140,128,92,68,86,116,140,146,134,128,134,140,86,116,140,146,134,128,134,140,
164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,170,140,116,110,122,128,122,116,
170,140,116,110,122,128,122,116,86,116,140,146,134,128,134,140,86,116,140,146,134,128,134,140,86,116,140,146,134,128,134,140,
164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,86,116,140,146,134,128,134,140,170,140,116,110,122,128,122,116,
134,140,140,122,92,92,128,164,122,116,116,134,164,164,128,92,74,116,146,158,140,122,128,140,74,116,146,158,140,122,128,140,
122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,182,140,110,98,116,134,128,116,
182,140,110,98,116,134,128,116,74,116,146,158,140,122,128,140,74,116,146,158,140,122,128,140,74,116,146,158,140,122,128,140,
122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,74,116,146,158,140,122,128,140,182,140,110,98,116,134,128,116,
176,182,170,128,80,68,92,128,80,74,86,128,176,188,164,128,80,122,164,170,134,116,116,128,80,122,164,170,134,116,116,128,
80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,176,134,92,86,122,140,140,128,
176,134,92,86,122,140,140,128,80,122,164,170,134,116,116,128,80,122,164,170,134,116,116,128,80,122,164,170,134,116,116,128,
80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,80,122,164,170,134,116,116,128,176,134,92,86,122,140,140,128,
128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,128,164,188,176,128,86,74,80,128,140,140,122,86,92,134,176,
128,116,116,134,170,164,122,80,128,164,188,176,128,86,74,80,128,92,68,80,128,170,182,176,128,164,188,176,128,86,74,80,
128,92,68,80,128,170,182,176,128,140,140,122,86,92,134,176,128,116,116,134,170,164,122,80,128,164,188,176,128,86,74,80,
128,116,116,134,170,164,122,80,128,140,140,122,86,92,134,176,128,116,116,134,170,164,122,80,128,140,140,122,86,92,134,176,
116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,92,128,164,164,134,116,116,122,116,128,134,116,98,110,140,182,
140,128,122,140,158,146,116,74,92,128,164,164,134,116,116,122,164,128,92,92,122,140,140,134,92,128,164,164,134,116,116,122,
164,128,92,92,122,140,140,134,116,128,134,116,98,110,140,182,140,128,122,140,158,146,116,74,92,128,164,164,134,116,116,122,
140,128,122,140,158,146,116,74,116,128,134,116,98,110,140,182,140,128,122,140,158,146,116,74,116,128,134,116,98,110,140,182,
116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,68,92,128,140,140,140,146,164,116,122,128,122,110,116,140,170,
140,134,128,134,146,140,116,86,68,92,128,140,140,140,146,164,188,164,128,116,116,116,110,92,68,92,128,140,140,140,146,164,
188,164,128,116,116,116,110,92,116,122,128,122,110,116,140,170,140,134,128,134,146,140,116,86,68,92,128,140,140,140,146,164,
140,134,128,134,146,140,116,86,116,122,128,122,110,116,140,170,140,134,128,134,146,140,116,86,116,122,128,122,110,116,140,170,
134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,80,92,116,128,134,146,158,170,134,140,134,128,122,116,122,128,
122,116,122,128,134,140,134,128,80,92,116,128,134,146,158,170,176,164,140,128,122,110,98,86,80,92,116,128,134,146,158,170,
176,164,140,128,122,110,98,86,134,140,134,128,122,116,122,128,122,116,122,128,134,140,134,128,80,92,116,128,134,146,158,170,
122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,128,122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,128,
170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,128,122,116,122,128,134,140,134,170,158,146,134,128,116,92,80,
86,98,110,122,128,140,164,176,128,122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,128,122,116,122,128,134,140,134,
128,134,140,134,128,122,116,122,170,158,146,134,128,116,92,80,86,98,110,122,128,140,164,176,128,122,116,122,128,134,140,134,
86,98,110,122,128,140,164,176,170,158,146,134,128,116,92,80,86,98,110,122,128,140,164,176,170,158,146,134,128,116,92,80,
164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,170,140,116,110,122,128,122,116,164,146,140,140,140,128,92,68,
92,110,116,116,116,128,164,188,170,140,116,110,122,128,122,116,86,116,140,146,134,128,134,140,170,140,116,110,122,128,122,116,
86,116,140,146,134,128,134,140,164,146,140,140,140,128,92,68,92,110,116,116,116,128,164,188,170,140,116,110,122,128,122,116,
92,110,116,116,116,128,164,188,164,146,140,140,140,128,92,68,92,110,116,116,116,128,164,188,164,146,140,140,140,128,92,68,
122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,182,140,110,98,116,134,128,116,122,116,116,134,164,164,128,92,
134,140,140,122,92,92,128,164,182,140,110,98,116,134,128,116,74,116,146,158,140,122,128,140,182,140,110,98,116,134,128,116,
74,116,146,158,140,122,128,140,122,116,116,134,164,164,128,92,134,140,140,122,92,92,128,164,182,140,110,98,116,134,128,116,
134,140,140,122,92,92,128,164,122,116,116,134,164,164,128,92,134,140,140,122,92,92,128,164,122,116,116,134,164,164,128,92,
80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,176,134,92,86,122,140,140,128,80,74,86,128,176,188,164,128,
176,182,170,128,80,68,92,128,176,134,92,86,122,140,140,128,80,122,164,170,134,116,116,128,176,134,92,86,122,140,140,128,
80,122,164,170,134,116,116,128,80,74,86,128,176,188,164,128,176,182,170,128,80,68,92,128,176,134,92,86,122,140,140,128,
176,182,170,128,80,68,92,128,80,74,86,128,176,188,164,128,176,182,170,128,80,68,92,128,80,74,86,128,176,188,164,128,
128,164,188,176,128,86,74,80,128,140,140,122,86,92,134,176,128,92,68,80,128,170,182,176,128,140,140,122,86,92,134,176,
128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,128,164,188,176,128,86,74,80,
128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,128,164,188,176,128,86,74,80,128,116,116,134,170,164,122,80,
128,116,116,134,170,164,122,80,128,116,116,134,170,164,122,80,128,116,116,134,170,164,122,80,128,140,140,122,86,92,134,176,
92,128,164,164,134,116,116,122,116,128,134,116,98,110,140,182,164,128,92,92,122,140,140,134,116,128,134,116,98,110,140,182,
116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,92,128,164,164,134,116,116,122,
116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,92,128,164,164,134,116,116,122,140,128,122,140,158,146,116,74,
140,128,122,140,158,146,116,74,140,128,122,140,158,146,116,74,140,128,122,140,158,146,116,74,116,128,134,116,98,110,140,182,
68,92,128,140,140,140,146,164,116,122,128,122,110,116,140,170,188,164,128,116,116,116,110,92,116,122,128,122,110,116,140,170,
116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,68,92,128,140,140,140,146,164,
116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,68,92,128,140,140,140,146,164,140,134,128,134,146,140,116,86,
140,134,128,134,146,140,116,86,140,134,128,134,146,140,116,86,140,134,128,134,146,140,116,86,116,122,128,122,110,116,140,170,
80,92,116,128,134,146,158,170,134,140,134,128,122,116,122,128,176,164,140,128,122,110,98,86,134,140,134,128,122,116,122,128,
134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,80,92,116,128,134,146,158,170,
134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,80,92,116,128,134,146,158,170,122,116,122,128,134,140,134,128,
122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,128,
128,122,116,122,128,134,140,134,170,158,146,134,128,116,92,80,128,134,140,134,128,122,116,122,170,158,146,134,128,116,92,80,
170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,128,122,116,122,128,134,140,134,
170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,128,122,116,122,128,134,140,134,86,98,110,122,128,140,164,176,
86,98,110,122,128,140,164,176,86,98,110,122,128,140,164,176,86,98,110,122,128,140,164,176,170,158,146,134,128,116,92,80,
170,140,116,110,122,128,122,116,164,146,140,140,140,128,92,68,86,116,140,146,134,128,134,140,164,146,140,140,140,128,92,68,
164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,170,140,116,110,122,128,122,116,
164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,170,140,116,110,122,128,122,116,92,110,116,116,116,128,164,188,
92,110,116,116,116,128,164,188,92,110,116,116,116,128,164,188,92,110,116,116,116,128,164,188,164,146,140,140,140,128,92,68,
182,140,110,98,116,134,128,116,122,116,116,134,164,164,128,92,74,116,146,158,140,122,128,140,122,116,116,134,164,164,128,92,
122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,182,140,110,98,116,134,128,116,
122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,182,140,110,98,116,134,128,116,134,140,140,122,92,92,128,164,
134,140,140,122,92,92,128,164,134,140,140,122,92,92,128,164,134,140,140,122,92,92,128,164,122,116,116,134,164,164,128,92,
176,134,92,86,122,140,140,128,80,74,86,128,176,188,164,128,80,122,164,170,134,116,116,128,80,74,86,128,176,188,164,128,
80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,176,134,92,86,122,140,140,128,
80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,176,134,92,86,122,140,140,128,176,182,170,128,80,68,92,128,
176,182,170,128,80,68,92,128,176,182,170,128,80,68,92,128,176,182,170,128,80,68,92,128,80,74,86,128,176,188,164,128,
128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,128,164,188,176,128,86,74,80,
128,116,116,134,170,164,122,80,128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,
128,164,188,176,128,86,74,80,128,92,68,80,128,170,182,176,128,92,68,80,128,170,182,176,128,164,188,176,128,86,74,80,
128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,
116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,92,128,164,164,134,116,116,122,
140,128,122,140,158,146,116,74,116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,
92,128,164,164,134,116,116,122,164,128,92,92,122,140,140,134,164,128,92,92,122,140,140,134,92,128,164,164,134,116,116,122,
116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,
116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,68,92,128,140,140,140,146,164,
140,134,128,134,146,140,116,86,116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,
68,92,128,140,140,140,146,164,188,164,128,116,116,116,110,92,188,164,128,116,116,116,110,92,68,92,128,140,140,140,146,164,
116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,
134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,80,92,116,128,134,146,158,170,
122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,
80,92,116,128,134,146,158,170,176,164,140,128,122,110,98,86,176,164,140,128,122,110,98,86,80,92,116,128,134,146,158,170,
134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,
170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,128,122,116,122,128,134,140,134,
86,98,110,122,128,140,164,176,170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,
128,122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,122,116,122,128,134,140,134,
170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,
164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,170,140,116,110,122,128,122,116,
92,110,116,116,116,128,164,188,164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,
170,140,116,110,122,128,122,116,86,116,140,146,134,128,134,140,86,116,140,146,134,128,134,140,170,140,116,110,122,128,122,116,
164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,
122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,182,140,110,98,116,134,128,116,
134,140,140,122,92,92,128,164,122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,
182,140,110,98,116,134,128,116,74,116,146,158,140,122,128,140,74,116,146,158,140,122,128,140,182,140,110,98,116,134,128,116,
122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,
80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,176,134,92,86,122,140,140,128,
176,182,170,128,80,68,92,128,80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,
176,134,92,86,122,140,140,128,80,122,164,170,134,116,116,128,80,122,164,170,134,116,116,128,176,134,92,86,122,140,140,128,
80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,
128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,128,164,188,176,128,86,74,80,
128,164,188,176,128,86,74,80,128,164,188,176,128,86,74,80,128,164,188,176,128,86,74,80,128,164,188,176,128,86,74,80,
128,116,116,134,170,164,122,80,128,140,140,122,86,92,134,176,128,116,116,134,170,164,122,80,128,140,140,122,86,92,134,176,
128,140,140,122,86,92,134,176,128,116,116,134,170,164,122,80,128,92,68,80,128,170,182,176,128,92,68,80,128,170,182,176,
116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,92,128,164,164,134,116,116,122,
92,128,164,164,134,116,116,122,92,128,164,164,134,116,116,122,92,128,164,164,134,116,116,122,92,128,164,164,134,116,116,122,
140,128,122,140,158,146,116,74,116,128,134,116,98,110,140,182,140,128,122,140,158,146,116,74,116,128,134,116,98,110,140,182,
116,128,134,116,98,110,140,182,140,128,122,140,158,146,116,74,164,128,92,92,122,140,140,134,164,128,92,92,122,140,140,134,
116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,68,92,128,140,140,140,146,164,
68,92,128,140,140,140,146,164,68,92,128,140,140,140,146,164,68,92,128,140,140,140,146,164,68,92,128,140,140,140,146,164,
140,134,128,134,146,140,116,86,116,122,128,122,110,116,140,170,140,134,128,134,146,140,116,86,116,122,128,122,110,116,140,170,
116,122,128,122,110,116,140,170,140,134,128,134,146,140,116,86,188,164,128,116,116,116,110,92,188,164,128,116,116,116,110,92,
134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,80,92,116,128,134,146,158,170,
80,92,116,128,134,146,158,170,80,92,116,128,134,146,158,170,80,92,116,128,134,146,158,170,80,92,116,128,134,146,158,170,
122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,128,122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,128,
134,140,134,128,122,116,122,128,122,116,122,128,134,140,134,128,176,164,140,128,122,110,98,86,176,164,140,128,122,110,98,86,
170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,128,122,116,122,128,134,140,134,
128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,
86,98,110,122,128,140,164,176,170,158,146,134,128,116,92,80,86,98,110,122,128,140,164,176,170,158,146,134,128,116,92,80,
170,158,146,134,128,116,92,80,86,98,110,122,128,140,164,176,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,
164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,170,140,116,110,122,128,122,116,
170,140,116,110,122,128,122,116,170,140,116,110,122,128,122,116,170,140,116,110,122,128,122,116,170,140,116,110,122,128,122,116,
92,110,116,116,116,128,164,188,164,146,140,140,140,128,92,68,92,110,116,116,116,128,164,188,164,146,140,140,140,128,92,68,
164,146,140,140,140,128,92,68,92,110,116,116,116,128,164,188,86,116,140,146,134,128,134,140,86,116,140,146,134,128,134,140,
122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,182,140,110,98,116,134,128,116,
182,140,110,98,116,134,128,116,182,140,110,98,116,134,128,116,182,140,110,98,116,134,128,116,182,140,110,98,116,134,128,116,
134,140,140,122,92,92,128,164,122,116,116,134,164,164,128,92,134,140,140,122,92,92,128,164,122,116,116,134,164,164,128,92,
122,116,116,134,164,164,128,92,134,140,140,122,92,92,128,164,74,116,146,158,140,122,128,140,74,116,146,158,140,122,128,140,
80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,176,134,92,86,122,140,140,128,
176,134,92,86,122,140,140,128,176,134,92,86,122,140,140,128,176,134,92,86,122,140,140,128,176,134,92,86,122,140,140,128,
176,182,170,128,80,68,92,128,80,74,86,128,176,188,164,128,176,182,170,128,80,68,92,128,80,74,86,128,176,188,164,128,
80,74,86,128,176,188,164,128,176,182,170,128,80,68,92,128,80,122,164,170,134,116,116,128,80,122,164,170,134,116,116,128,
128,140,140,122,86,92,134,176,128,140,140,122,86,92,134,176,128,164,188,176,128,86,74,80,128,116,116,134,170,164,122,80,
128,164,188,176,128,86,74,80,128,92,68,80,128,170,182,176,128,116,116,134,170,164,122,80,128,164,188,176,128,86,74,80,
128,140,140,122,86,92,134,176,128,92,68,80,128,170,182,176,128,92,68,80,128,170,182,176,128,140,140,122,86,92,134,176,
128,116,116,134,170,164,122,80,128,116,116,134,170,164,122,80,128,116,116,134,170,164,122,80,128,116,116,134,170,164,122,80,
116,128,134,116,98,110,140,182,116,128,134,116,98,110,140,182,92,128,164,164,134,116,116,122,140,128,122,140,158,146,116,74,
92,128,164,164,134,116,116,122,164,128,92,92,122,140,140,134,140,128,122,140,158,146,116,74,92,128,164,164,134,116,116,122,
116,128,134,116,98,110,140,182,164,128,92,92,122,140,140,134,164,128,92,92,122,140,140,134,116,128,134,116,98,110,140,182,
140,128,122,140,158,146,116,74,140,128,122,140,158,146,116,74,140,128,122,140,158,146,116,74,140,128,122,140,158,146,116,74,
116,122,128,122,110,116,140,170,116,122,128,122,110,116,140,170,68,92,128,140,140,140,146,164,140,134,128,134,146,140,116,86,
68,92,128,140,140,140,146,164,188,164,128,116,116,116,110,92,140,134,128,134,146,140,116,86,68,92,128,140,140,140,146,164,
116,122,128,122,110,116,140,170,188,164,128,116,116,116,110,92,188,164,128,116,116,116,110,92,116,122,128,122,110,116,140,170,
140,134,128,134,146,140,116,86,140,134,128,134,146,140,116,86,140,134,128,134,146,140,116,86,140,134,128,134,146,140,116,86,
134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,80,92,116,128,134,146,158,170,122,116,122,128,134,140,134,128,
80,92,116,128,134,146,158,170,176,164,140,128,122,110,98,86,122,116,122,128,134,140,134,128,80,92,116,128,134,146,158,170,
134,140,134,128,122,116,122,128,176,164,140,128,122,110,98,86,176,164,140,128,122,110,98,86,134,140,134,128,122,116,122,128,
122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,128,134,140,134,128,
170,158,146,134,128,116,92,80,170,158,146,134,128,116,92,80,128,122,116,122,128,134,140,134,86,98,110,122,128,140,164,176,
128,122,116,122,128,134,140,134,128,134,140,134,128,122,116,122,86,98,110,122,128,140,164,176,128,122,116,122,128,134,140,134,
170,158,146,134,128,116,92,80,128,134,140,134,128,122,116,122,128,134,140,134,128,122,116,122,170,158,146,134,128,116,92,80,
86,98,110,122,128,140,164,176,86,98,110,122,128,140,164,176,86,98,110,122,128,140,164,176,86,98,110,122,128,140,164,176,
164,146,140,140,140,128,92,68,164,146,140,140,140,128,92,68,170,140,116,110,122,128,122,116,92,110,116,116,116,128,164,188,
170,140,116,110,122,128,122,116,86,116,140,146,134,128,134,140,92,110,116,116,116,128,164,188,170,140,116,110,122,128,122,116,
164,146,140,140,140,128,92,68,86,116,140,146,134,128,134,140,86,116,140,146,134,128,134,140,164,146,140,140,140,128,92,68,
92,110,116,116,116,128,164,188,92,110,116,116,116,128,164,188,92,110,116,116,116,128,164,188,92,110,116,116,116,128,164,188,
122,116,116,134,164,164,128,92,122,116,116,134,164,164,128,92,182,140,110,98,116,134,128,116,134,140,140,122,92,92,128,164,
182,140,110,98,116,134,128,116,74,116,146,158,140,122,128,140,134,140,140,122,92,92,128,164,182,140,110,98,116,134,128,116,
122,116,116,134,164,164,128,92,74,116,146,158,140,122,128,140,74,116,146,158,140,122,128,140,122,116,116,134,164,164,128,92,
134,140,140,122,92,92,128,164,134,140,140,122,92,92,128,164,134,140,140,122,92,92,128,164,134,140,140,122,92,92,128,164,
80,74,86,128,176,188,164,128,80,74,86,128,176,188,164,128,176,134,92,86,122,140,140,128,176,182,170,128,80,68,92,128,
176,134,92,86,122,140,140,128,80,122,164,170,134,116,116,128,176,182,170,128,80,68,92,128,176,134,92,86,122,140,140,128,
80,74,86,128,176,188,164,128,80,122,164,170,134,116,116,128,80,122,164,170,134,116,116,128,80,74,86,128,176,188,164,128,
176,182,170,128,80,68,92,128,176,182,170,128,80,68,92,128,176,182,170,128,80,68,92,128,176,182,170,128,80,68,92,128,
};
