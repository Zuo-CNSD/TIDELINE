#include "scene.glsl"
in vec3 world;
in vec3 local;
in vec3 N;
in vec4 tint;
in vec2 uv;
in vec4 props;
layout(location=0)out vec4 beauty;
layout(location=1)out vec4 surface;
uniform sampler2D deckMap;
uniform sampler2D detailMap;
uniform sampler2D stoneMap;
uniform sampler2D alloyMap;
uniform sampler2D decals;
uniform sampler2D leafMap;
uniform vec4 vehicleFX;
uniform vec3 jetColor;
float border(vec2 p,float w){
    vec2 q=abs(fract(p)-.5);
    return smoothstep(.5-w,.50,max(q.x,q.y));
}
vec3 triplanar(sampler2D tex,vec3 p,vec3 n){
    vec3 m=n*n;m*=m;m/=max(.0001,m.x+m.y+m.z);
    return texture(tex,p.zy).rgb*m.x+texture(tex,p.xz).rgb*m.y+texture(tex,p.xy).rgb*m.z;
}
vec3 perturb(vec3 normal,vec2 st,vec2 xy,float weight){
    vec3 dx=dFdx(world),dy=dFdy(world);
    vec2 tx=dFdx(st),ty=dFdy(st);
    vec3 n1=cross(dy,normal);
    vec3 n2=cross(normal,dx);
    vec3 t=n1*tx.x+n2*ty.x,b=n1*tx.y+n2*ty.y;
    float scale=inversesqrt(max(1.e-16,max(dot(t,t),dot(b,b))));
    return normalize(normal+(t*xy.x+b*xy.y)*scale*weight);
}
vec3 decalAt(float index,vec2 st){
    vec2 corner=vec2(mod(floor(index+.5),4.),floor((index+.5)*.25));
    st=clamp(vec2(st.x,1.-st.y),vec2(.002,.008),vec2(.998,.992));
    return texture(decals,(corner+st)/vec2(4.,8.)).rgb;
}
vec3 windows(vec2 tex,vec3 base,vec3 n,vec3 refl,inout vec3 light,float seed,bool tower){
    vec2 cell=tex*vec2(.5,.31)+vec2(seed*12.83,seed*6.);
    if(tower)cell*=vec2(.73,.91);
    vec2 box=abs(fract(cell)-.5);
    vec2 idx=floor(cell);
    float random=hash(idx);
    float row=hash(vec2(seed,idx.y));
    float power=step(.62,random*.73+row*.49);
    float shade=1.-smoothstep(.365,.491,max(box.x*.93,box.y*1.1));
    float separator=1.-smoothstep(.45,.49,max(box.x,box.y));
    float floorBand=step(.18,fract(cell.y*.33));
    vec3 outside=skyProbe(normalize(refl+vec3(.004*row,.008*random,0.)),2.3);
    vec3 glass=mix(base,vec3(.08,.142,.20)+.49*sqrt(max(vec3(0.),outside)),.58);
    vec3 glowCol=mix(vec3(.31,.76,1.),vec3(1.,.627,.285),step(.49,row));
    if(course>1.5&&course<2.5)glowCol=mix(glowCol,vec3(1.,.09,.44),step(.872,row));
    float strength=course<.5?.083:course<1.5?.7:1.25;
    float blind=mix(.33,1.,step(box.y,.28+.15*random));
    light+=power*shade*blind*strength*glowCol*(.12+random*.95)*floorBand;
    vec3 trim=mix(.54*base,base*.95,separator);
    return mix(trim,glass*(.79+random*.18),shade*(.33+.67*floorBand));
}
void main(){
    vec3 eye=cameraPos-world;
    float dist=max(1.e-4,length(eye));
    vec3 V=eye/dist;
    vec3 n=normalize(N);
    vec3 base=tint.rgb;
    float rough=props.x,metal=props.y;
    int style=int(props.z+.5);
    float arg=props.w,occlusion=1.,mirror=0.;
    vec3 lit=vec3(0.);
    float intensity=tint.w;
    vec3 reflection=reflect(-V,n);
    if(style==1){
        vec2 st=uv;
        base=texture(deckMap,st).rgb;
        vec3 detail=texture(detailMap,st).rgb;
        vec3 nval=texture(noiseMap,st*1.784).rgb;
        float puddle=smoothstep(.33,.76,nval.r*.79+nval.g*.29);
        float wetter=wet*(.51+.49*puddle);
        base*=1.-.235*wetter;
        float curb=smoothstep(.368,.5,abs(st.x-.5));
        occlusion-=curb*.48;
        rough=clamp(detail.b-.378*wetter,.084,.86);
        vec2 bump=detail.xy*2.-1.;
        float s=1.-smoothstep(27.,145.,dist);
        if(wet>.88)bump+=(texture(noiseMap,st*4.+seconds*.074).rg-.5)*.22;
        n=perturb(n,st,bump,.188*s);
        metal=.086;
        mirror=wetter*(1.-rough);
        // Strips of reflected rail light fall off toward the lane centre.
        float edgeDistance=(.5-abs(st.x-.5))*34.;
        vec3 side=mix(vec3(.023,.39,.81),vec3(.86,.038,.22),step(.5,st.x)*step(1.6,course));
        lit+=side*wet*pow2(max(0.,1.-edgeDistance*.16))*(.35+.56*nval.g);
    }else if(style==2||style==15){
        vec2 st=abs(n.y)>.68?world.xz:abs(n.x)>.69?world.zy:world.xy;
        vec3 panel=texture(alloyMap,st*max(.015,arg)).rgb;
        base*=.48+.69*panel;
    }else if(style==3||style==11){
        vec3 rock=triplanar(stoneMap,world*.036,n);
        vec3 grain=texture(noiseMap,world.xz*.01+vec2(world.y*.011)).rgb;
        base*=rock*1.72;
        if(style==3&&course<.5){
            float grass=smoothstep(.23,.69,n.y+grain.x*.43+arg-.324);
            base=mix(base,(vec3(.071,.236,.103)+grain*.147)*(.49+rock.r),grass);
        }
        if(style==11){
            float snow=smoothstep(.17,.48,n.y+grain.r*.35+arg-.16);
            base=mix(base,vec3(.866,.954,1.)*(.85+.18*grain.r),snow);
            lit+=vec3(.02,.138,.203)*(1.-snow)*grain.b;
        }
        occlusion*=.75+.38*grain.x;
        rough=.91;
    }else if(style==4||style==24){
        base=windows(uv,base,n,reflection,lit,arg,style==24);
        mirror=.16;
    }else if(style==5||style==28){
        float flake=texture(noiseMap,local.xz*1.2+local.y*.44).b;
        if(style==5&&arg>.75){
            float q=abs(local.x)*1.7+local.z*.88;
            if(arg<1.5){
                float line=fract(1.19*q+.14*sin(local.z*3.7));
                base=mix(base,vec3(.031,.95,.83),1.-smoothstep(.016,.061,abs(line-.5)));
                base*=.52+.77*smoothstep(-2.,2.,local.z);
            }else if(arg<2.5){
                float line=fract(q*.62);
                base=mix(base,vec3(.24,.029,.087),smoothstep(.71,.746,line));
                base=mix(base,vec3(1.,.81,.19),1.-smoothstep(.012,.037,abs(line-.641)));
            }else if(arg<3.5){
                float x=local.z*1.1+abs(local.x);
                float v=fract(q+floor(x*6.)*.1);
                base=mix(base,vec3(.91,.096,.65),smoothstep(.76,.818,v));
                base=mix(base,vec3(.07,.93,1.),1.-smoothstep(.008,.035,abs(v-.64)));
            }else{
                vec3 foil=.57+.42*cos(q*1.1+vec3(0.,1.9,3.8)+4.2*dot(V,n));
                base=mix(base,vec3(.096,.61,.84),.54*smoothstep(-2.4,2.,local.z));
                lit+=pow2(1.-sat(dot(V,n)))*foil*.51;
            }
            metal=.57;rough=.175;
        }
        rough+=.092*(flake-.5);
        base*=.991+.044*(flake-.5);mirror=.17;
    }else if(style==6||style==29){
        vec3 ink=decalAt(arg,uv);
        if(style==29){
            if(ink.r<.38)discard;
            base*=smoothstep(.24,.89,ink.r);
        }else base*=ink;
        if(tint.w>1.)intensity*=.94+.06*sin(uv.y*490.);
    }else if(style==7){
        base*=.55+.65*sat(n.y);
        rough=.123;metal=.78;mirror=.37;
    }else if(style==8||style==23){
        vec3 tex=texture(noiseMap,world.xz*.041+world.y*.083).rgb;
        vec3 grain=texture(noiseMap,world.xz*.24+world.y*.257).rgb;
        float variation=tex.y*.53+tex.z*.18+grain.z*.29;
        base*=.57+variation*.98;
        if(style==23){
            vec3 leaf=texture(leafMap,uv).rgb;
            if(leaf.r<.42)discard;
            base*=vec3(.94,.94,.81)*(.56+leaf.g*1.06);
            base.rg+=vec2(.091,.073)*leaf.b;
            n=normalize(n+vec3(grain.g-.5,.77+tex.g,tex.b-.5));
        }else{
            n=normalize(n+(grain-.5)*.84);
            base*=.94;
        }
        lit+=base*base*max(0.,dot(-n,lightDir))*.24;
    }else if(style==9){
        float x=abs(uv.x*2.-1.);
        float stripe=fract((uv.y+.21*x)*4.-seconds*1.2);
        float shape=(1.-smoothstep(.46,.52,stripe))*smoothstep(.016,.056,stripe);
        float rim=smoothstep(.86,.91,x);
        intensity=1.85+shape*3.75+rim*1.6;
        base*=.38+.62*max(shape,rim);
        lit+=vec3(.156,.22,.296)*max(shape,rim);
    }else if(style==10){
        vec2 c=local.xz*64.+local.y*36.;
        base*=.87+.23*step(.5,fract((floor(c.x)+floor(c.y))*.5));
        rough=.49;
    }else if(style==12){
        float l=smoothstep(.32,.47,abs(fract(uv.x*arg)-.5));
        base*=.33+.67*l;rough=.41;
    }else if(style==16){
        float q=min(1.,length(uv-.5)*1.85);
        base=mix(mix(jetColor,vec3(1.),.8),jetColor,q);
        intensity=(3.+vehicleFX.x*3.+vehicleFX.y*8.)*(1.-q*.6);
    }else if(style==21){
        float x=uv.x,y=uv.y;
        float a=1.-smoothstep(.225,.257,abs(fract(x*arg+abs(y-.5)*.7)-.5));
        base=mix(vec3(.046,.079,.108),base,a);intensity*=a;
    }else if(style==22){
        base*=mix(.24,1.,step(.5,fract(uv.x*arg+uv.y*.85)));
    }else if(style==25){
        base*=.87+.26*texture(noiseMap,local.xy*1.8+local.z).b;
    }else if(style==26){
        base*=mix(.17,1.,step(.5,fract((floor(uv.x*arg)+floor(uv.y*3.))*.5)));
    }else if(style==27){
        intensity*=.23+vehicleFX.z*2.8+vehicleFX.x*.6+vehicleFX.y;
    }
    reflection=reflect(-V,n);
    float nl=max(.0,dot(n,lightDir)),nv=max(.015,dot(n,V));
    float gloss=1.-rough;
    float shadow=1.;
    if(nl>.0001||style==1)shadow=visibility(world,n);
    vec3 color=base*base;
    vec3 fill=mix(groundCourse.rgb,skyAmbient.rgb,sat(n.y*.49+.51));
    vec3 key=keyWet.rgb*(nl*shadow*.446);
    float skyView=1.-focus.w*.61;
    if(dist<140.&&style!=3&&style!=11)fill*=mix(skyView,1.,smoothstep(65.,140.,dist));
    vec3 diffuse=color*(key+fill*(.87-.16*metal))*(1.-metal*.51);
    vec3 halfVec=normalize(lightDir+V);
    float nh=max(.0001,dot(halfVec,n));
    float vh=max(.0001,dot(halfVec,V));
    float a2=max(.0025,pow2(rough*rough));
    float ggx=a2/max(.000004,PI*pow2(nh*nh*(a2-1.)+1.));
    float geom=1./max(.01,4.*mix(nv,1.,rough*.58)*mix(nl,1.,rough*.58));
    vec3 f0=mix(vec3(.038),color,metal);
    vec3 spec=keyWet.rgb*(shadow*nl*ggx*geom)*mix(f0,vec3(1.),pow5(1.-vh));
    vec3 fresnel=mix(f0,vec3(1.),pow5(1.-nv));
    vec3 env=skyProbe(reflection,2.+rough*6.);
    env=mix(groundCourse.rgb*.68,env,smoothstep(-.31,.078,reflection.y));
    env*=skyView;
    vec3 highlight=env*fresnel*(.16+gloss*gloss*.87);
    if(style==1)highlight*=.51+.46*wet;
    if(style==5||style==7||style==28){
        float rim=pow(1.-nv,2.3);
        highlight+=skyAmbient.rgb*rim*(.186+.17*gloss);
        highlight+=mix(vec3(.07,.27,.46),jetColor,.38)*max(-n.y,0.)*.156;
        highlight+=env*(.063+.18*rim);
    }
    if(style==7)highlight+=skyAmbient.rgb*.044;
    if(style==1||style==2||style==5||style==7||style==10||style==25){
        vec3 toHover=focus.xyz-world;
        float blob=1.-smoothstep(0.,8.3,length(toHover));
        lit+=jetColor*blob*blob*.075*max(.0,-dot(normalize(toHover),cameraFront));
    }
    lit+=intensity*color;
    vec3 radiance=(diffuse+spec+highlight)*occlusion+lit;
    radiance+=skyAmbient.rgb*effects.z*.47*color;
    beauty=vec4(atmosphere(radiance,-V,dist,world.y),1.);
    surface=vec4(encodeNormal(n),mirror,rough);
}
