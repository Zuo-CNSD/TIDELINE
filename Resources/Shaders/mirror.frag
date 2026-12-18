#include "scene.glsl"
in vec3 world;
in vec3 N;
in vec4 tint;
in vec2 uv;
in vec4 props;
layout(location=0)out vec4 beauty;
void main(){
    if(world.y<-.2)discard;
    vec3 n=normalize(N);vec3 base=tint.rgb*tint.rgb;
    vec3 diff=base*(skyAmbient.rgb*.64+keyWet.rgb*(max(0.,dot(n,lightDir))*.4)+tint.a);
    if(abs(props.z-4.)<.1||abs(props.z-24.)<.1){
        float p=hash(floor(uv*vec2(.5,.33)));
        diff+=vec3(.46,.33,.287)*step(.7,p)*(course<.5?.23:1.);
    }
    float dist=length(cameraPos-world);
    beauty=vec4(atmosphere(diff,(world-cameraPos)/dist,dist,world.y),1.);
}
