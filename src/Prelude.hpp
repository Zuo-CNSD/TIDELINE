#pragma once
#include "Math.hpp"
namespace tide {
// Electronic orchestration of J.S. Bach, WTC I, Prelude in C major, BWV 846.
// Kroll, Bach-Gesellschaft Ausgabe XIV, Leipzig 1866. See Resources/Audio.
struct Prelude {
    static constexpr int tableSize=4096;
    struct Key {
        float phase=0,phase2=0,step=0,step2=0,level=0,pan=0;
        float amp=0,edge=0,attack=0,decay=0,fade=0,duration=0,age=0;
        int timbre=0;
    };
    struct Tap {
        std::vector<float> samples;
        float damp=0;
        size_t i=0;
        void allocate(int count){samples.assign(count,0.f);}
        float tap(float dry,float loss);
    };
    std::array<std::array<float,tableSize>,4> waves{};
    std::array<Key,40> notes{};
    std::array<Tap,6> taps;
    unsigned cursor=0;
    float smoothing=0,urgency=0,focus=0,accent=0,cut=0,active=0;
    float sampleRate=48000;
    double position=0;
    int bar=0,unit=0,repeat=0;
    V2 soft{},last{};
    void init(int rate);
    void update(int room,int course,float boost);
    V2 sample();
private:
    float wave(float phase,int t)const;
    void strike(int midi,int color,float level,float pan,float length,float brightness=0);
    void advance();
    float bpm=84,heat=0,boosted=0;
    int district=0;
};
} // namespace tide
