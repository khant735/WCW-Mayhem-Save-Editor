#version 450
layout(location=0) in vec3 position;
layout(location=1) in vec2 pixelUV;
layout(location=2) in float modelHeight;
layout(location=3) in uint materialIndex;
layout(location=4) in float solidShade;
layout(location=0) out vec2 uv;
layout(location=1) out float height;
layout(location=2) flat out uint material;
layout(location=3) flat out float shade;
void main() {
    gl_Position=vec4(position,1.0);
    uv=pixelUV; height=modelHeight; material=materialIndex; shade=solidShade;
}
