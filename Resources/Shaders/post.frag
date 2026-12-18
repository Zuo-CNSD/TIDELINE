#include "scene.glsl"
uniform sampler2D src;
uniform sampler2D bloomMap;
uniform sampler2D hazeMap;
uniform sampler2D depthMap;
uniform int grade;
in vec2 uv;
out vec4 color;
vec3 film(vec3 v){
    v=max(v,vec3(0.));
    return clamp((v*(2.39*v+.045))/(v*(2.27*v+.68)+.181),0.,1.);
}
vec3 readColor(vec2 p){return textureLod(src,p,0.).rgb;}
vec3 antialias(vec2 p){
    vec2 texel=viewport.xy;
    vec3 mid=readColor(p);
    vec3 nw=readColor(p+vec2(-1,1)*texel);
    vec3 se=readColor(p+vec2(1,-1)*texel);
    vec3 ne=readColor(p+vec2(1,1)*texel);
    vec3 sw=readColor(p+vec2(-1,-1)*texel);
    vec4 l=sqrt(max(vec4(lum(nw),lum(se),lum(ne),lum(sw)),vec4(0.)));
    float lm=sqrt(max(0.,lum(mid)));
    float l0=min(lm,min(min(l.x,l.y),min(l.z,l.w)));
    float l1=max(lm,max(max(l.x,l.y),max(l.z,l.w)));
    if(l1-l0<max(.043,.135*l1))return mid;
    vec2 dir=vec2(l.y+l.w-l.x-l.z,l.x+l.w-l.y-l.z);
    float red=max(.008,(l.x+l.y+l.z+l.w)*.03125);
    dir=clamp(dir/(min(abs(dir.x),abs(dir.y))+red),vec2(-6.),vec2(6.))*texel;
    vec3 a=.5*(readColor(p+dir*.16667)+readColor(p-dir*.16667));
    vec3 b=.5*a+.25*(readColor(p+dir*.5)+readColor(p-dir*.5));
    float la=sqrt(max(lum(b),0.));
    return mix(mid,la<l0||la>l1?a:b,.86);
}
float sunOpen(vec2 pos){
    float visible=0.;
    for(int i=0;i<8;++i){
        float f=float(i)*2.399;
        vec2 p=pos+.0095*vec2(cos(f),sin(f))*vec2(1./aspect,1.);
        visible+=step(.999943,textureLod(depthMap,clamp(p,vec2(.005),vec2(.995)),0.).r);
    }
    return visible*.125;
}
float arcGlow(vec2 p,float r,float w){
    return exp(-abs(length(p)-r)*w);
}
vec3 lensLight(vec2 pos){
    if(lens.z<=0.)return vec3(0.);
    vec2 toSun=lens.xy-.5;
    float open=lens.w;
    vec2 d=(pos-lens.xy)*vec2(aspect,1.);
    float halo=1./(1.+dot(d,d)*86.);
    vec3 v=sunColor()*(halo*.27+.14*pow(halo,4.));
    float line=exp(-abs(d.y)*262.-abs(d.x)*4.);
    v+=sunColor()*line*.31;
    if(quality>.45){
        vec2 coord=(pos-.5)*vec2(aspect,1.);
        vec2 dir=toSun*vec2(aspect,1.);
        v+=vec3(.151,.249,.41)*arcGlow(coord+dir*.74,.115,65.)*.078;
        v+=vec3(.16,.288,.276)*exp(-dot(coord+dir*.52,coord+dir*.52)*375.)*.26;
        v+=vec3(.42,.192,.078)*exp(-dot(coord+dir*1.26,coord+dir*1.26)*28.)*.27;
    }
    return v*open*sunOpen(lens.xy);
}
vec2 lensRain(vec2 p){
    vec2 cell=p*vec2(19.*aspect,19.);
    vec2 id=floor(cell);
    float phase=hash(id);
    vec2 loc=fract(cell)-.5+(vec2(hash(id+17.94),hash(id-16.1))-.5)*.45;
    float life=fract(phase*71.+seconds*(.32+phase*.21));
    loc.y+=.31*life*life;
    float size=(.033+.117*phase)*smoothstep(.0,.14,life)*(1.-smoothstep(.71,1.,life));
    float d=length(loc*vec2(1.,.86));
    float k=(1.-smoothstep(size*.28+.0001,size+.0002,d))*smoothstep(.29,.72,length(p-.5)*1.48);
    return loc*k*.077;
}
void main(){
    vec2 p=uv;
    vec2 center=p-.5;
    float r=length(center);
    float edge=smoothstep(.18,.72,r);
    if(fogRain.w>.5&&quality>.45)p+=lensRain(p)*fogRain.w;
    vec3 base=antialias(p);
    float speed=motion.x;
    float amount=sat(speed*.25+motion.y*.78);
    if(amount>.018){
        float near=1.-smoothstep(.999,.99996,texture(depthMap,p).r);
        vec2 offset=(p-vec2(.5,.54))*amount*(.023+.081*edge)*near;
        offset.x+=motion.z*amount*.012*edge;
        vec3 blur=vec3(0.);
        for(int i=0;i<6;i++)blur+=readColor(p-offset*(float(i)+.6)/6.);
        base=mix(base,blur/6.,min(.74,(.15+edge*.86)*amount));
    }
    if(quality>.5){
        vec2 fringe=center*(.0009+motion.y*.0022)*edge;
        base.r=mix(base.r,readColor(p+fringe).r,.43);
        base.b=mix(base.b,readColor(p-fringe).b,.43);
    }
    vec3 bloom=texture(bloomMap,p).rgb+texture(hazeMap,p).rgb*1.41;
    base+=bloom*(course>1.5?.162:.106);
    base+=lensLight(p);
    base*=1.-.227*pow2(r*1.45);
    base*=waterExposure.w;
    base=mix(vec3(lum(base)),base,1.087);
    vec3 result=film(base);
    result=pow(result,vec3(.454545));
    if(grade==1)result=pow(result,vec3(.9,.992,1.13))*vec3(1.04,.963,.918);
    if(grade==2)result=vec3(dot(result,vec3(.27,.67,.06)))*vec3(.98,1.,1.02);
    if(grade==3)result=mix(vec3(lum(result)),result,1.32)*vec3(.93,1.016,1.072);
    result+=motion.w*.155*vec3(1.,.148,.065)*edge;
    result+=vec3(hash(gl_FragCoord.xy+fract(seconds)*31.)-.5)*(.0067+edge*.003);
    color=vec4(result,1.);
}
