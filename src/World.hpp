#pragma once
#include "Renderer.hpp"
#include "Race.hpp"
#include "Noise.hpp"
#include <atomic>
namespace tide {
enum class ActorKind {Turbine,Glider,Ferry,Shuttle,Beacons,Lift,Orbit};
struct Actor{
    ActorKind kind=ActorKind::Turbine;
    V3 position{};
    float yaw=0;
    float size=1;
    float phase=0;
    V3 direction{};
};
struct SetDesign:WorldData{
    std::vector<Actor> actors;
    std::array<int,4> pieceSizes{};
};
struct SetBuilder {
    const Track& track;
    SetDesign& data;
    Mesh& m;
    int id;
    Rand rng;
    Noise noise;
    bool night,ice;
    Material shell,pale,metal,rubber,accent,shine,safety;
    SetBuilder(const Track& track,SetDesign& data);
    void build(const std::string& root,std::atomic<int>* progress=nullptr);
    void ribbon();
    void pitLine();
    void borders();
    void gateway(float s,int number);
    void bridge(float a,float b,int n);
    void covered(float a,float b,bool enclosed);
    void hoops(float a,float b);
    void energyStrips();
    void outposts();
    void terrain();
    void urban();
    void horizon();
    void coast();
    void headland(V3 center,V3 size,float phase,int detail);
    void turbine(V3 position,float size,float azimuth);
    void tower(V3 pos,float width,float length,float height,float angle,int type);
    void ad(V3 center,V3 right,V3 up,int label,float power=0.f);
};
void rotors(Mesh& m);
} // namespace tide
