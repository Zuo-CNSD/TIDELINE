#include "scene.glsl"
layout(location=0)in vec3 vertex;
out vec3 world;
out vec3 bigNormal;
void swell(vec2 d,float f,float h,float speed){
    float p=dot(world.xz,d)*f+seconds*speed;
    world.y+=h*sin(p);
    bigNormal.xz-=d*(h*f*cos(p));
}
void main(){
    world=vertex+vec3(cameraPos.x,0.,cameraPos.z);
    bigNormal=vec3(0.,1.,0.);
    swell(vec2(.64,.78),.143,.29,1.2);swell(vec2(-.68,.72),.303,.12,1.65);
    swell(vec2(.9,-.43),.058,.39,.724);
    gl_Position=vp*vec4(world,1.);
}
