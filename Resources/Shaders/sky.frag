#include "scene.glsl"
in vec2 uv;
layout(location=0)out vec4 beauty;
layout(location=1)out vec4 surface;
float stars(vec3 d,float k){
    vec2 p=sphereUV(d)*vec2(2873.,729.)*k;
    vec2 id=floor(p);
    float n=hash(id);
    float r=length(fract(p)-.5);
    return smoothstep(.979,1.,n)*exp(-r*r*32.)*(.9+sin(n*219.)*.67);
}
vec3 aurora(vec3 d){
    vec3 c=vec3(0.);
    float az=atan(d.x,-d.z);
    float h=d.y;
    float angle=az*.3183099+seconds*.005;
    for(int i=0;i<3;i++){
        float f=float(i);
        float a=angle+f*.485+sin(az*2.+seconds*.2+f*2.)*.052;
        float y=.22+f*.121+.091*sin(az*3.+f*4.+seconds*.14)+.052*cos(az*7.+f)+.018*sin(az*16.+f*3.+seconds*.21);
        float delta=h-y;
        float softness=.024+.026*sin(az*2.+seconds*.09+f)*.5;
        float bands=texture(noiseMap,vec2(a*.84+delta*.018,.13*f+seconds*.0017)).g;
        float ray=texture(noiseMap,vec2(a+delta*.061,.61*f+.23)).b;
        float strength=smoothstep(-softness,.007,delta)*exp(-max(0.,delta)*9.);
        float m=smoothstep(-.55,.77,sin(az*2.+f*2.1+.43+seconds*.04)+bands*.65);
        vec3 hue=mix(vec3(.046,1.,.62),vec3(.28,.123,.791),sat(delta*5.+f*.13));
        c+=hue*strength*m*(bands*bands*.95+ray*.16);
    }
    return c;
}
void main(){
    vec3 d=viewDir(uv);
    vec3 sky=skyProbe(d,0.);
    if(course<.5)sky*=mix(vec3(.63,.84,1.),vec3(.91,.96,1.),smoothstep(.36,1.44,sky.r));
    float nearHorizon=1.-smoothstep(-.09,.036,d.y);
    float mu=max(0.,dot(lightDir,d));
    sky=mix(sky,fogTint*(1.+.28*pow(mu,7.)),nearHorizon*.79);
    float radius=course<.5?.017:course<1.5?.041:.037;
    float r=length(d-lightDir);
    float disk=1.-smoothstep(radius-.0008,radius+.0008,r);
    if(course<1.5){
        sky+=sunColor()*(disk*12.+.51*pow(mu,173.)+1.52*pow(mu,1500.));
    }else if(course>2.5){
        sky+=aurora(d)*smoothstep(.032,.19,d.y);
        sky+=vec3(.9,1.,1.)*(stars(d,1.)+.37*stars(d,.46))*smoothstep(.1,.47,d.y);
        float lunar=texture(noiseMap,d.xy*2.87).r;
        sky+=sunColor()*(disk*(1.48+lunar*.82)+.26*pow(mu,148.));
    }
    if(course>1.5&&course<2.5)sky+=skyAmbient.rgb*effects.z*(.2+.8*mu);
    beauty=vec4(sky,1.);
    surface=vec4(.5,.5,0.,1.);
}
