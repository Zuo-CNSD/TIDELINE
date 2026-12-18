#include "Prelude.hpp"
namespace tide {
namespace {
// Each row uses the five source tones of one measure of the arpeggiated
// passage. The bass note and second note are allowed to ring under the right
// hand, with a wider register when the vehicles are in motion.
constexpr int source[][5]={
    {60,64,67,72,76},{60,62,69,74,77},{59,62,67,74,77},{60,64,67,72,76},
    {60,64,69,76,81},{60,62,66,69,74},{59,62,67,74,79},{59,60,64,67,72},
    {57,60,64,67,72},{50,57,62,66,72},{55,59,62,67,71},{55,58,64,67,73},
    {53,57,62,69,74},{53,56,62,65,71},{52,55,60,67,72},{52,53,57,60,65},
    {50,53,57,60,65},{43,50,55,59,65},{48,52,55,60,64},{48,55,58,60,64},
    {41,53,57,60,64},{42,48,57,60,63},{44,53,59,60,62},{43,53,55,59,62},
    {43,52,55,60,64},{43,50,55,60,65},{43,50,55,59,65},{43,51,57,60,66},
    {43,52,55,60,67},{43,50,55,60,65},{43,50,55,59,65}
};
constexpr int notesInCell[]={0,1,2,3,4,2,3,4};
}
void Prelude::init(int rate){
    sampleRate=float(rate);
    for(int i=0;i<tableSize;++i){
        float p=tau*float(i)/tableSize;
        auto partial=[&](int n){return std::sin(n*p);};
        waves[0][i]=partial(1);
        waves[1][i]=.69f*partial(1)+.19f*partial(2)+.14f*partial(3)+.061f*partial(5)+.04f*partial(8);
        waves[2][i]=.74f*partial(1)-.14f*partial(3)+.054f*partial(5)-.036f*partial(7);
        float bright=0;
        for(int n=1;n<14;++n)bright+=partial(n)*(.507f/n);
        waves[3][i]=bright;
    }
    int delays[]={8873,13103,3343,3593,4909,5351};
    for(int i=0;i<6;++i)taps[i].allocate(delays[i]);
    active=1;
}
float Prelude::Tap::tap(float dry,float loss){
    float past=samples[i];
    damp+=(past-damp)*.53f;
    samples[i]=dry+damp*loss;
    if(++i==samples.size())i=0;
    return past;
}
float Prelude::wave(float phase,int t)const{
    float x=phase*tableSize;
    int j=int(x);
    auto& table=waves[t];
    return lerp(table[j&(tableSize-1)],table[(j+1)&(tableSize-1)],x-j);
}
void Prelude::update(int room,int course,float boost){
    district=clamp(course,0,3);
    heat=room==1?1.f:room==2?.31f:0.f;
    boosted=heat*sat(boost);
}
void Prelude::strike(int midi,int color,float level,float pan,float length,float brightness){
    auto& n=notes[cursor++%notes.size()];
    n={};
    n.step=440.f*std::exp2((midi-69)*(1.f/12.f))/sampleRate;
    n.step2=n.step*(color==0?2.006f:color==2?.9973f:1.0036f);
    n.timbre=color;n.amp=level;n.pan=pan;
    n.attack=1.f/(sampleRate*(color==0?.004f:color==2?.044f:.0019f));
    n.decay=std::exp(-(color==0?3.81f:color==2?.89f:color==1?5.16f:10.44f)/sampleRate);
    n.fade=std::exp(-12.31f/sampleRate);
    n.duration=length*sampleRate;n.level=1.f;n.edge=brightness;
}
void Prelude::advance(){
    int k=unit%8;
    auto& measure=source[bar];
    int key=measure[notesInCell[k]];
    float seconds=15.f/bpm,c=urgency;
    float shape=1.f-.45f*std::abs(.5f-bar/31.f);
    float right=(unit>=8?1.f:-1.f);
    float bias=(key-63)*.014f+.15f*right;
    // Both the distant mallets and the short lead articulate the Bach part.
    float dynamic=k<2?.89f:k==4?1.f:.77f;
    strike(key,0,(.153f-.063f*c)*dynamic*shape,bias,seconds*(k<2?7.8f:3.6f),.32f);
    if(c>.005f){
        float accentLevel=(unit%4==0?1.21f:1.f);
        strike(key,1,c*.122f*accentLevel*dynamic,-bias*.72f,seconds*1.98f,.23f+.29f*focus);
        if(k>=2)strike(key+(bar>=12?12:0),3,c*(.068f+focus*.054f),right*.39f,seconds*1.9f,.21f);
    }
    if(k<2){
        int base=key-(key>=52?12:0);
        strike(base,2,.078f*shape,k==0?-.26f:.26f,seconds*8,.48f);
        if(k==0){
            // Octave doubling follows the left hand, including the long G pedal.
            int low=key>=48?key-24:key-12;
            strike(low,2,.115f+.09f*c,0,seconds*7.87f,.22f);
            strike(low+12,1,c*.126f,0,seconds*3.5f,.19f);
            accent=.38f+.62f*c;
        }
    }
    if(unit%4==0&&c>.005f){
        // Percussive attack of the accented sixteenths, at the same pitches.
        strike(key-12,3,c*.087f,right*.07f,.113f,.35f);
    }
    if(++unit==16){
        unit=0;
        if(++bar==int(std::size(source))){bar=0;++repeat;}
    }
}
V2 Prelude::sample(){
    if(!active)return {};
    urgency+=(heat-urgency)*.000016f;
    focus+=(boosted-focus)*.000098f;
    float rate=std::array<float,4>{132.f,126.f,145.f,138.f}[district];
    bpm=lerp(81.f,rate,urgency);
    if(position<=0){
        advance();position+=1;
    }
    position-=bpm/(15.*sampleRate);
    accent*=.99979f;
    V2 out{};
    for(auto& n:notes){
        if(n.amp==0)continue;
        float env=sat(n.age*n.attack)*n.level;
        float a=wave(n.phase,n.timbre),b=wave(n.phase2,n.timbre==0?0:1);
        float v=n.amp*env*lerp(a,b,n.edge);
        out.x+=v*(1.f-n.pan);out.y+=v*(1.f+n.pan);
        n.phase+=n.step;n.phase2+=n.step2;
        if(n.phase>=1)n.phase-=1;
        if(n.phase2>=1)n.phase2-=1;
        n.level*=n.decay;
        if(++n.age>n.duration)n.level*=n.fade;
        if(n.level<.0015f)n.amp=0;
    }
    float brighten=.14f+urgency*.25f+.20f*focus;
    soft+=(out-soft)*brighten;
    V2 dry=soft;
    float wetL=taps[0].tap(dry.y,.27f),wetR=taps[1].tap(dry.x,.32f);
    float spaceL=taps[2].tap(dry.x+wetR*.29f,.67f)+taps[4].tap(dry.y,.64f);
    float spaceR=taps[3].tap(dry.y+wetL*.31f,.66f)+taps[5].tap(dry.x,.65f);
    V2 hall=V2{wetL*.33f+spaceL*.186f,wetR*.33f+spaceR*.186f}*((1.f-.45f*urgency)*(1.f-.41f*accent));
    V2 mix=dry+hall;
    last+=(mix-last)*.0014f;
    return (mix-last)*(1.18f-.17f*urgency);
}
} // namespace tide
