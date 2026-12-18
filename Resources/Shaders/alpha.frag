#include "scene.glsl"
in vec3 world;
in vec3 local;
in vec3 N;
in vec4 tint;
in vec2 uv;
in vec4 props;
layout(location=0)out vec4 beauty;
uniform float ghost;
uniform int emissive;
void main(){
    float dist=length(world-cameraPos);
    if(ghost>0.){
        vec3 n=normalize(N);
        float rim=1.-abs(dot(n,normalize(cameraPos-world)));
        float line=.78+.22*sin(local.y*107.-seconds*11.);
        float strength=(.09+pow(rim,2.)*.47)*line;
        beauty=vec4(.076,.84,1.52,strength*ghost);
        return;
    }
    int style=int(props.z+.5);
    vec3 c=tint.rgb;
    float a=tint.a;
    vec2 q=uv*2.-1.;
    if(style==16){
        float t=sat(uv.y);
        float turb=.88+.24*texture(noiseMap,vec2(t*2.-seconds*3.,uv.x*.33)).b;
        float pressure=(1.-t)*pow(sat(1.-q.x*q.x),1.6)*turb;
        float core=pow(sat(1.-abs(q.x)),3.)*(1.-t);
        c=mix(c,vec3(1.),.42*core)*(.7+core*2.);
        a*=pressure;
    }else if(style==17){
        float d2=dot(q,q);
        a*=max(0.,exp(-d2*4.6)-.011);
    }else if(style==18){
        a*=smoothstep(.0,.091,uv.x)*(1.-smoothstep(.69,1.,uv.x))*sqrt(sat(1.-abs(q.y)));
    }else if(style==19){
        a*=pow(sat(1.-dot(q,q)),1.9);
    }else if(style==25){
        a*=pow2(sat(1.-abs(q.x)))*(1.-uv.y);
    }else if(style==26){
        a*=pow2(sat(1.-abs(q.x)));
    }
    if(emissive==1)beauty=vec4(c*a*exp(-dist*haze),0.);
    else beauty=vec4(c,a);
}
