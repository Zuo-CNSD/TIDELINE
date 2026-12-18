#include "scene.glsl"
uniform sampler2D waveMap;
uniform sampler2D reflectionMap;
in vec3 world;
in vec3 bigNormal;
layout(location=0)out vec4 beauty;
layout(location=1)out vec4 surface;
void main(){
    vec3 V=cameraPos-world;
    float dist=length(V);V/=dist;
    vec2 adv=vec2(.037,.045)*seconds;
    vec3 a=texture(waveMap,world.xz*.023+adv*.41).rgb;
    vec3 b=texture(waveMap,world.zx*.084-adv*.7).grb;
    vec3 c=texture(waveMap,world.xz*.223+vec2(adv.y,-adv.x)).rgb;
    vec2 curl=((a.rg-.5)*.39+(b.rg-.5)*.26+(c.rg-.5)*.175)*(1.-smoothstep(350.,2200.,dist));
    vec3 n=normalize(bigNormal+vec3(curl.x,0.,curl.y));
    float nv=sat(dot(n,V));
    float fresnel=.042+.88*pow5(1.-nv);
    vec3 r=reflect(-V,n);
    vec3 env=skyProbe(r,1.62);
    if(quality>.5){
        vec4 p=mirrorVP*vec4(world,1.);
        vec2 q=p.xy/p.w*.5+.5+n.xz*vec2(.087,.128)*clamp(104./dist,.25,1.);
        vec2 a=1.-abs(q*2.-1.);
        float e=smoothstep(0.,.18,min(a.x,a.y));
        if(e>.001)env=mix(env,texture(reflectionMap,q).rgb,e);
    }
    float ndl=sat(dot(n,lightDir));
    float shadow=visibility(world,n);
    vec3 halfVec=normalize(V+lightDir);
    float glitter=sat(dot(n,halfVec));
    float spec=pow(glitter,615.)*6.5+pow(glitter,102.)*.72+pow(glitter,3000.)*19.;
    vec3 water=waterExposure.rgb*(.38+.58*ndl*shadow+.41*a.b+.31*b.b);
    float crest=smoothstep(.62,.91,a.b*.66+b.b*.42+.27*world.y);
    water+=skyAmbient.rgb*crest*.64;
    vec3 lit=mix(water,env,fresnel)+keyWet.rgb*shadow*spec;
    beauty=vec4(atmosphere(lit,-V,dist,0.),1.);
    surface=vec4(encodeNormal(n),0.,.12);
}
