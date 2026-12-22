#version 450
layout(location=0) in vec2 uv;
layout(location=1) in float height;
layout(location=2) flat in uint material;
layout(location=3) flat in float shade;
layout(location=0) out vec4 colour;
layout(set=0,binding=0,std430) readonly buffer Materials { uvec4 slots[]; };
layout(set=0,binding=1,std430) readonly buffer Texels { uint rgba[]; };
layout(push_constant) uniform Options { uint filterMode; uint wash; float phase; uint reserved; } options;
int wrapPixel(int x,int n) { return ((x%n)+n)%n; }
vec4 texel(uvec4 slot,ivec2 p) {
    uint x=uint(wrapPixel(p.x,int(slot.y))),y=uint(wrapPixel(p.y,int(slot.z)));
    return unpackUnorm4x8(rgba[slot.x+y*slot.y+x]);
}
float kernel(float x) {
    x=abs(x);
    if(options.filterMode==1u) return max(0.0,1.0-x);
    if(x<1.0) return (1.5*x-2.5)*x*x+1.0;
    if(x<2.0) return ((-0.5*x+2.5)*x-4.0)*x+2.0;
    return 0.0;
}
vec4 materialSample(uvec4 slot) {
    if(options.filterMode==0u) return texel(slot,ivec2(floor(uv)));
    vec2 centre=uv-0.5;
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
void main() {
    if(shade<0.0) { colour=vec4(100.0,205.0,235.0,255.0)/255.0; return; }
    if(material==0xffffffffu) { colour=vec4(vec3(shade),1.0); return; }
    vec4 c=materialSample(slots[material]);
    // CPU path rounds alpha to 8 bits before the cutout comparison.
    if(options.filterMode==0u ? c.a==0.0 : c.a<0.5) discard;
    if(options.wash!=0u) {
        float lum=dot(c.rgb,vec3(0.2126,0.7152,0.0722));
        vec3 wave=0.5+0.5*cos(vec3(options.phase+height*0.012)+vec3(0,2.0943951,4.1887902));
        c.rgb=clamp(mix(c.rgb,(0.2+0.8*wave)*(0.35+0.65*lum),0.55),0.0,1.0);
    }
    colour=vec4(c.rgb,1.0);
}
