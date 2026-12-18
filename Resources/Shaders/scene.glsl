layout(std140) uniform Scene {
    mat4 vp;
    mat4 lightNear;
    mat4 lightFar;
    mat4 mirrorVP;
    vec4 eyeTime;
    vec4 forwardLens;
    vec4 rightAspect;
    vec4 upNear;
    vec4 sunHaze;
    vec4 keyWet;
    vec4 skyAmbient;
    vec4 groundCourse;
    vec4 fogRain;
    vec4 waterExposure;
    vec4 viewport;
    vec4 effects;
    vec4 motion;
    vec4 lens;
    vec4 focus;
};
#define cameraPos eyeTime.xyz
#define seconds eyeTime.w
#define cameraFront forwardLens.xyz
#define cameraRight rightAspect.xyz
#define cameraUp upNear.xyz
#define lightDir sunHaze.xyz
#define fogTint fogRain.rgb
#define course groundCourse.w
#define wet keyWet.a
#define haze sunHaze.w
#define tangentFov forwardLens.w
#define aspect rightAspect.w
#define quality effects.w
uniform sampler2D skyMap;
uniform sampler2D noiseMap;
uniform sampler2DShadow shadowNear;
uniform sampler2DShadow shadowFar;
const float PI=3.14159265;
const float TAU=6.2831853;
float sat(float v){return clamp(v,0.,1.);}
float pow2(float v){return v*v;}
float pow5(float v){return v*v*v*v*v;}
float hash(vec2 p){
    vec3 v=fract(vec3(p.xyx)*vec3(.1031,.11369,.13787));
    v+=dot(v,v.yzx+19.19);
    return fract((v.x+v.y)*v.z);
}
float lum(vec3 c){return dot(c,vec3(.2126,.7152,.0722));}
vec3 viewDir(vec2 p){
    vec2 t=(p*2.-1.)*tangentFov;
    return normalize(cameraFront+cameraRight*(t.x*aspect)+cameraUp*t.y);
}
vec2 sphereUV(vec3 d){
    return vec2(atan(d.x,-d.z)/TAU+.5,1.-(asin(clamp(d.y,-.122,1.))+.12)/(PI*.5+.12));
}
vec3 skyProbe(vec3 d,float level){
    vec2 st=sphereUV(d);
    st.x+=.00022*seconds;
    vec3 t=textureLod(skyMap,st,level).rgb;
    return 4.*t*t;
}
vec3 sunColor(){
    if(course<.5)return vec3(1.,.927,.78);
    if(course<1.5)return vec3(1.,.495,.165);
    if(course<2.5)return vec3(.34,.63,1.);
    return vec3(.69,.85,1.);
}
vec3 atmosphere(vec3 c,vec3 d,float dist,float altitude){
    float f=exp(-dist*haze*clamp(1.-altitude*.00103,.58,1.36));
    float light=pow(sat(dot(lightDir,d)),5.);
    vec3 dim=fogTint*mix(.79,1.12,1.-sat(d.y*1.1+.12));
    vec3 airy=mix(dim,sunColor()*max(.35,lum(dim)*1.74),.46*light);
    return mix(airy,c,f);
}
float distantShadow(vec3 p){
    vec3 far=(lightFar*vec4(p,1.)).xyz*.5+.5;
    far.z-=.00032;
    if(max(abs(far.x-.5),abs(far.y-.5))>.499)return 1.;
    return texture(shadowFar,far);
}
float visibility(vec3 p,vec3 n){
    vec3 q=(lightNear*vec4(p+n*.058,1.)).xyz*.5+.5;
    float edge=max(abs(q.x-.5),abs(q.y-.5));
    if(edge>=.497||quality<-.5)return distantShadow(p+n*.56);
    q.z-=.00008+.000145*(1.-abs(dot(lightDir,n)));
    vec2 v=viewport.z*vec2(.82,.4);
    float shadow=texture(shadowNear,q);
    if(quality>.45){
        shadow+=texture(shadowNear,q+vec3(v,0.));
        shadow+=texture(shadowNear,q-vec3(v,0.));
        shadow+=texture(shadowNear,q+vec3(-v.y,v.x,0.));
        shadow+=texture(shadowNear,q+vec3(v.y,-v.x,0.));
        shadow*=.2;
    }
    if(edge>.437)shadow=mix(shadow,distantShadow(p+n*.5),smoothstep(.437,.497,edge));
    return shadow;
}
vec2 encodeNormal(vec3 n){
    n/=abs(n.x)+abs(n.y)+abs(n.z);
    vec2 v=n.z>=0.?n.xy:(1.-abs(n.yx))*mix(vec2(-1.),vec2(1.),step(vec2(0.),n.xy));
    return v*.5+.5;
}
vec3 decodeNormal(vec2 u){
    vec2 p=u*2.-1.;
    vec3 n=vec3(p.xy,1.-abs(p.x)-abs(p.y));
    float t=clamp(-n.z,0.,1.);
    n.xy+=mix(vec2(t),vec2(-t),step(vec2(0.),n.xy));
    return normalize(n);
}
