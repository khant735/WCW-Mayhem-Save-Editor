#version 450
// Independent display filtering for the 512x512 intermediate model render.
layout(set=0,binding=0) uniform sampler2D modelImage;
layout(push_constant) uniform DisplayOptions { uint filterMode; } options;
layout(location=0) in vec2 uv;
layout(location=0) out vec4 colour;
vec4 tap(ivec2 p) {
    return texelFetch(modelImage,clamp(p,ivec2(0),textureSize(modelImage,0)-1),0);
}
float kernel(float x) {
    x=abs(x);
    if(options.filterMode==1u) return max(0.0,1.0-x);
    if(x<1.0) return (1.5*x-2.5)*x*x+1.0;
    if(x<2.0) return ((-0.5*x+2.5)*x-4.0)*x+2.0;
    return 0.0;
}
void main() {
    vec2 source=uv*vec2(textureSize(modelImage,0));
    if(options.filterMode==0u) { colour=tap(ivec2(floor(source)));return; }
    vec2 centre=source-0.5;ivec2 base=ivec2(floor(centre));
    int lo=options.filterMode==2u?-1:0,hi=options.filterMode==2u?2:1;
    vec4 accum=vec4(0.0);
    for(int j=lo;j<=hi;++j) for(int i=lo;i<=hi;++i) {
        ivec2 p=base+ivec2(i,j);
        accum+=tap(p)*kernel(centre.x-float(p.x))*kernel(centre.y-float(p.y));
    }
    colour=clamp(accum,0.0,1.0);
}
