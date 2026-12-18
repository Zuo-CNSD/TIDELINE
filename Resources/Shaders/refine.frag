#include "scene.glsl"
uniform sampler2D beautyMap;
uniform sampler2D surfaceMap;
uniform sampler2D depthMap;
in vec2 uv;
out vec4 color;
float linearDepth(vec2 uv){
    return upNear.w/max(1.e-6,1.00002-textureLod(depthMap,uv,0.).r);
}
vec3 reconstruct(vec2 coord,float z){
    vec2 d=(coord*2.-1.)*tangentFov*z;
    return cameraFront*z+cameraRight*(d.x*aspect)+cameraUp*d.y;
}
float ambientOcclusion(vec3 p,vec3 n,float z,float seed){
    float o=0.;
    vec2 axis=vec2(cos(seed),sin(seed));
    float r=.95/(z*tangentFov*2.);
    int samples=quality>1.5?10:6;
    for(int i=0;i<10;i++){
        if(i>=samples)break;
        axis=mat2(-.7374,.6755,-.6755,-.7374)*axis;
        vec2 q=uv+axis*min(.06,r)*(.27+.12*float(i))*vec2(1./aspect,1.);
        vec3 v=reconstruct(q,linearDepth(q))-p;
        float d2=dot(v,v);
        o+=max(.0,dot(v,n)*inversesqrt(.0001+d2)-.075)*sat(1.-d2*.235);
    }
    return sat(1.-o*1.35/float(samples));
}
vec4 traceReflection(vec3 origin,vec3 direction,float rough,float seed){
    float dist=.18+.077*seed;
    float stepSize=.16;
    vec4 result=vec4(0.);
    vec3 start=origin+cameraPos;
    for(int i=0;i<24;++i){
        dist+=stepSize;stepSize*=1.195;
        vec3 p=start+direction*dist;
        vec4 clip=vp*vec4(p,1.);
        if(clip.w<.3)break;
        vec2 q=clip.xy/clip.w*.5+.5;
        if(any(lessThan(q,vec2(.002)))||any(greaterThan(q,vec2(.998))))break;
        float delta=clip.w-linearDepth(q);
        if(delta>.036 && delta<.36+stepSize*2.2){
            float lo=dist-stepSize,hi=dist;
            for(int j=0;j<4;++j){
                float t=(lo+hi)*.5;
                vec4 proj=vp*vec4(start+direction*t,1.);
                q=proj.xy/proj.w*.5+.5;
                if(proj.w>linearDepth(q))hi=t;else lo=t;
            }
            vec2 margin=1.-abs(q*2.-1.);
            float visibility=smoothstep(0.,.12,min(margin.x,margin.y))*(1.-smoothstep(27.,63.,dist));
            vec2 off=vec2(1./aspect,1.)*(.00034+.0017*rough);
            vec3 sampleColor=texture(beautyMap,q).rgb*.48;
            sampleColor+=.26*(texture(beautyMap,q+off).rgb+texture(beautyMap,q-off).rgb);
            result=vec4(sampleColor,visibility);
            break;
        }
    }
    return result;
}
void main(){
    vec4 src=texture(beautyMap,uv);
    float z=linearDepth(uv);
    if(z>218.){color=src;return;}
    vec4 surface=texture(surfaceMap,uv);
    vec3 n=decodeNormal(surface.rg);
    vec3 p=reconstruct(uv,z);
    float random=hash(gl_FragCoord.xy);
    if(z<85.)src.rgb*=mix(ambientOcclusion(p,n,z,random*TAU),1.,smoothstep(42.,85.,z));
    if(z<135. && surface.b>.08 && surface.a<.56){
        vec3 d=normalize(p);vec3 r=reflect(d,n);
        float grazing=pow(1.-sat(-dot(n,d)),2.);
        float power=surface.b*(.38+.48*grazing);
        if(power>.045){
            vec4 reflected=traceReflection(p+n*.072,r,surface.a,random);
            src.rgb=mix(src.rgb,reflected.rgb,sat(power*reflected.a));
        }
    }
    color=src;
}
