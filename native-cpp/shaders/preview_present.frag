#version 450
// The source texture is the actual model target, independent of the output.
layout(set=0,binding=0) uniform sampler2D modelImage;
layout(push_constant) uniform DisplayOptions { uint filterMode; uint fxaa; float bloom; } options;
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
vec4 sampleDisplay(vec2 source,vec2 span) {
    if(max(span.x,span.y)>1.001) {
        // Exact area coverage for typical 1.5x–4x SSAA. For very large
        // reductions, bound the work by an 8x8 stratified footprint.
        vec2 stepSize=max(span,vec2(1.0));
        if(max(stepSize.x,stepSize.y)>7.0) {
            vec4 sum=vec4(0);
            for(int j=0;j<8;++j)for(int i=0;i<8;++i)
                sum+=tap(ivec2(floor(source+((vec2(i,j)+0.5)/8.0-0.5)*stepSize)));
            return sum/64.0;
        }
        vec2 lo=source-stepSize*0.5,hi=source+stepSize*0.5;
        ivec2 first=ivec2(floor(lo)),last=ivec2(ceil(hi));
        vec4 sum=vec4(0);
        for(int j=first.y;j<last.y;++j)for(int i=first.x;i<last.x;++i){
            vec2 p=vec2(i,j),weight=max(vec2(0),min(hi,p+1.0)-max(lo,p));
            sum+=tap(ivec2(i,j))*weight.x*weight.y;
        }
        return sum/(stepSize.x*stepSize.y);
    }
    if(options.filterMode==0u)return tap(ivec2(floor(source)));
    vec2 centre=source-0.5;ivec2 base=ivec2(floor(centre));
    int lo=options.filterMode==2u?-1:0,hi=options.filterMode==2u?2:1;
    vec4 accum=vec4(0.0);
    for(int j=lo;j<=hi;++j)for(int i=lo;i<=hi;++i){
        ivec2 p=base+ivec2(i,j);
        accum+=tap(p)*kernel(centre.x-float(p.x))*kernel(centre.y-float(p.y));
    }
    return clamp(accum,0.0,1.0);
}
float luma(vec4 c){return dot(c.rgb,vec3(0.299,0.587,0.114));}
vec4 glow(vec4 c,vec2 source,vec2 span){
    if(options.bloom<=0.0)return c;
    vec3 b=vec3(0.0);for(int j=-1;j<=1;++j)for(int i=-1;i<=1;++i){
      if(i==0&&j==0)continue;vec3 p=tap(ivec2(floor(source+vec2(i,j)*max(span,vec2(1))*3.0))).rgb;
      b+=p*max(max(p.r,p.g),p.b)*smoothstep(0.55,1.0,max(max(p.r,p.g),p.b));
    }
    return vec4(clamp(c.rgb+b*(options.bloom/8.0),0.0,1.0),c.a);
}
void main(){
    vec2 source=uv*vec2(textureSize(modelImage,0));
    vec2 span=abs(dFdx(source))+abs(dFdy(source));
    vec4 c=sampleDisplay(source,span);
    if(options.fxaa==0u){colour=glow(c,source,span);return;}
    // FXAA-style directional luma filter applied in output-pixel units.
    float nw=luma(sampleDisplay(source+span*vec2(-1,-1),span));
    float ne=luma(sampleDisplay(source+span*vec2(1,-1),span));
    float sw=luma(sampleDisplay(source+span*vec2(-1,1),span));
    float se=luma(sampleDisplay(source+span*vec2(1,1),span));
    float m=luma(c),lo=min(m,min(min(nw,ne),min(sw,se))),hi=max(m,max(max(nw,ne),max(sw,se)));
    if(hi-lo<max(0.0312,hi*0.125)){colour=glow(c,source,span);return;}
    vec2 dir=vec2(-(nw+ne-sw-se),nw+sw-ne-se);
    float reduce=max((nw+ne+sw+se)*0.03125,0.0078125);
    dir=clamp(dir/(min(abs(dir.x),abs(dir.y))+reduce),vec2(-8),vec2(8))*span;
    vec4 a=0.5*(sampleDisplay(source-dir/6.0,span)+sampleDisplay(source+dir/6.0,span));
    vec4 b=a*0.5+0.25*(sampleDisplay(source-dir*0.5,span)+sampleDisplay(source+dir*0.5,span));
    colour=glow(luma(b)<lo||luma(b)>hi?a:b,source,span);
}
