#version 450
layout(location=0) in vec2 uv;
layout(location=1) in float height;
layout(location=2) flat in uint material;
layout(location=3) flat in float shade;
layout(location=0) out vec4 colour;
layout(set=0,binding=0,std430) readonly buffer Materials { uvec4 slots[]; };
layout(set=0,binding=1,std430) readonly buffer Texels { uint rgba[]; };
layout(push_constant) uniform Options { uint filterMode; uint wash; float phase; uint sampling; } options;
int wrapPixel(int x,int n) { return ((x%n)+n)%n; }
vec4 texel(uvec4 slot,ivec2 p) {
    bool bounded=(slot.w&0x80000000u)!=0u;
    uint x=uint(bounded?clamp(p.x,0,int(slot.y)-1):wrapPixel(p.x,int(slot.y))),y=uint(bounded?clamp(p.y,0,int(slot.z)-1):wrapPixel(p.y,int(slot.z)));
    return unpackUnorm4x8(rgba[slot.x+y*slot.y+x]);
}
float kernel(float x) {
    x=abs(x);
    if(options.filterMode==1u) return max(0.0,1.0-x);
    if(x<1.0) return (1.5*x-2.5)*x*x+1.0;
    if(x<2.0) return ((-0.5*x+2.5)*x-4.0)*x+2.0;
    return 0.0;
}
// Slot .w is the number of packed levels, including the untouched base.
uvec4 levelSlot(uvec4 s,uint level) {
    for(uint i=0u;i<level;++i){s.x+=s.y*s.z;s.y=(s.y+1u)/2u;s.z=(s.z+1u)/2u;}
    return s;
}
vec4 materialSample(uvec4 slot,vec2 coord) {
    if(options.filterMode==0u) return texel(slot,ivec2(floor(coord)));
    vec2 centre=coord-0.5;
    ivec2 base=ivec2(floor(centre));
    vec4 accum=vec4(0.0);
    int lo=options.filterMode==2u?-1:0,hi=options.filterMode==2u?2:1;
    for(int j=lo;j<=hi;++j) for(int i=lo;i<=hi;++i) {
        ivec2 p=base+ivec2(i,j);
        vec4 c=texel(slot,p);
        accum+=vec4(c.rgb*c.a,c.a)*kernel(centre.x-float(p.x))*kernel(centre.y-float(p.y));
    }
    if(accum.a<=0.0) return vec4(0.0);
    return clamp(vec4(accum.rgb/accum.a,accum.a),0.0,1.0);
}
vec4 premult(vec4 c){return vec4(c.rgb*c.a,c.a);}
vec4 sampleFootprint(uvec4 slot,vec2 dx,vec2 dy){
    uint mip=options.sampling&255u,cap=max(1u,(options.sampling>>8u)&255u);
    if(mip==0u&&cap==1u)return materialSample(slot,uv);
    dx=clamp(dx,vec2(-65536.0),vec2(65536.0));dy=clamp(dy,vec2(-65536.0),vec2(65536.0));
    float a=dx.x*dx.x+dy.x*dy.x,b=dx.x*dx.y+dy.x*dy.y,c=dx.y*dx.y+dy.y*dy.y;
    float delta=length(vec2(a-c,2.0*b)),lambda=(a+c+delta)*0.5;
    float major=sqrt(max(0.0,lambda)),minor=sqrt(max(0.0,(a+c-delta)*0.5));
    vec2 axis=abs(b)>1e-8?normalize(vec2(b,lambda-a)):(c>a?vec2(0,1):vec2(1,0));
    uint taps=uint(clamp(ceil(major/max(1.0,minor)),1.0,float(cap)));
    float lod=mip==0u?0.0:clamp(log2(max(1.0,max(minor,major/float(taps)))),0.0,float((slot.w&0x7fffffffu)-1u));
    uint low=uint(floor(lod+(mip==1u?0.5:0.0))),high=mip==2u?min(low+1u,(slot.w&0x7fffffffu)-1u):low;
    float blend=high==low?0.0:lod-float(low);
    uvec4 s0=levelSlot(slot,low),s1=levelSlot(slot,high);
    vec2 scale0=vec2(s0.yz)/vec2(slot.yz),scale1=vec2(s1.yz)/vec2(slot.yz);
    vec4 acc=vec4(0.0);
    for(uint i=0u;i<taps;++i){
        vec2 p=uv+axis*((float(i)+0.5)/float(taps)-0.5)*min(major,65536.0);
        vec4 v=premult(materialSample(s0,p*scale0));
        if(blend>0.0)v=mix(v,premult(materialSample(s1,p*scale1)),blend);
        acc+=v;
    }
    if(acc.a<=0.0)return vec4(0.0);
    return clamp(vec4(acc.rgb/acc.a,acc.a/float(taps)),0.0,1.0);
}
void main() {
    // Derivatives evaluated before any per-face or alpha branch.
    vec2 dx=dFdx(uv),dy=dFdy(uv);
    if(shade<-1.5) { uint q=uint(-shade-2.0); uint d=(uint(gl_FragCoord.x)*13u+uint(gl_FragCoord.y)*29u)&63u; if(d>=((q>>18u)&63u)) discard; colour=vec4(vec3(q&63u,(q>>6u)&63u,(q>>12u)&63u)/63.0,1.0); return; }
    vec3 gain=vec3(1.0); float baseShade=shade;
    if(shade>1.5){uint q=uint(shade-2.0);vec3 v=vec3(q&127u,(q>>7u)&127u,(q>>14u)&127u);gain=mix(v/64.0,exp2((v-64.0)*14.0/63.0),greaterThan(v,vec3(64.0)));baseShade=0.65;}
    if(shade<0.0) { colour=vec4(100.0,205.0,235.0,255.0)/255.0; return; }
    if(material==0xffffffffu) { colour=vec4(clamp(vec3(baseShade)*gain,0.0,1.0),1.0); return; }
    vec4 c=sampleFootprint(slots[material],dx,dy);
    // CPU path rounds alpha to 8 bits before the cutout comparison.
    if(options.filterMode==0u&&(options.sampling&255u)==0u&&((options.sampling>>8u)&255u)<=1u ? c.a==0.0 : c.a<0.5) discard;
    if(options.wash!=0u) {
        float lum=dot(c.rgb,vec3(0.2126,0.7152,0.0722));
        vec3 wave=0.5+0.5*cos(vec3(options.phase+height*0.012)+vec3(0,2.0943951,4.1887902));
        c.rgb=clamp(mix(c.rgb,(0.2+0.8*wave)*(0.35+0.65*lum),0.55),0.0,1.0);
    }
    colour=vec4(clamp(c.rgb*gain,0.0,1.0),1.0);
}
