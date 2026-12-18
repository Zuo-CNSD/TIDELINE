#pragma once
#include "Game.hpp"
#include "Prelude.hpp"
#include <atomic>

namespace tide {
inline constexpr int soundHz=48000;
struct AudioScene{
    float gain=0,music=0,effects=0;
    float throttle=0,velocity=0,boost=0,drift=0,brake=0,sway=0,air=0;
    float transit=0,draft=0,underground=0,wet=0,surf=0;
    float passL=0,passR=0,doppler=0,motor=0,scale=1;
    int model=0,room=0,course=0,hitCount=0;
    float pair=0,guestGas=0,guestVelocity=0,guestBoost=0,guestBrake=0,guestDrift=0,guestAir=0,guestScale=1;
    struct Hit{int type=0;float amp=0,pan=0,seat=0;};
    std::array<Hit,24> hits;
    static AudioScene read(const Game& game,bool audible=true);
};
struct Stereo{
    float l=0,r=0;
    Stereo operator*(float x)const{return {l*x,r*x};}
    Stereo operator+(Stereo y)const{return {l+y.l,r+y.r};}
    Stereo& operator+=(Stereo y){l+=y.l;r+=y.r;return *this;}
};
class Mixer {
    Prelude arrangement;
    struct NoiseBand{
        float value=0;
        float next(float x,float k){return value+=k*(x-value);}
    };
    struct AirBus{
        NoiseBand surf,sub,sea,low,mid,high,fizz,distance,reflection;
        uint32_t source;
        int echoPos=0;
        std::array<float,7301> echo{};
        float random(){
            source^=source<<13;source^=source>>17;source^=source<<5;
            return int32_t(source)*(1.f/2147483648.f);
        }
        float rush(const AudioScene& a);
        float reflect(float x,float k,int n);
    };
    struct OneShot{
        float life=0,elapsed=0,attack=.001f,f0=0,range=0,phase=0;
        float chirp=0,noise=0,freq=0,window=0,grit=0,volume=0,pan=0;
        NoiseBand band,body;
        float next(float raw);
    };
    struct Turbine {
        float ring=0,impeller=0,casePhase=0,flywheel=0,variation=0,thump=0;
    } pilot,guest;
    float nearRotor=0,wetFilterL=0,wetFilterR=0;
    AirBus left{{},{},{},{},{},{},{},{},{},0xf1843c9e},right{{},{},{},{},{},{},{},{},{},0x818443af};
    std::array<OneShot,48> voices{};
    unsigned index=0;
    AudioScene target{},current{};
    std::array<AudioScene,128> fifo{};
    std::atomic<uint32_t> reader=0,writer=0;
    void read();
    void event(AudioScene::Hit hit);
    float turbine(Turbine& engine,bool other);
    Stereo mixFrame();
public:
    Mixer()=default;
    void prepare(const std::string& root);
    void push(const AudioScene& frame);
    void render(float* buffer,int frames);
};
} // namespace tide
