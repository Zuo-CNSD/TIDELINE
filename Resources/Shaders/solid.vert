#include "scene.glsl"
uniform mat4 model;
layout(location=0)in vec3 vertex;
layout(location=1)in vec3 normal;
layout(location=2)in vec4 rgba;
layout(location=3)in vec2 coord;
layout(location=4)in vec4 material;
out vec3 world;
out vec3 N;
out vec4 tint;
out vec2 uv;
out vec4 props;
out vec3 local;
void main(){
    world=(model*vec4(vertex,1.)).xyz;
    N=mat3(model)*normal;
    props=material;uv=coord;tint=rgba;
    local=vertex;
    gl_Position=vp*vec4(world,1.);
}
