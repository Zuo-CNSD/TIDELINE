#pragma once
#include "World.hpp"
#include "Ship.hpp"
namespace tide {
enum class Lens {Home,Grid,Hangar,Time,Replay,Photo};
struct ViewSpec {
    Lens lens=Lens::Home;
    int camera=0,hull=0,paint=0,filter=0,follow=0;
    float yaw=0,pitch=.212f,distance=13.f,fov=39,exposure=1;
    float clock=0,replayTime=0,aspect=16.f/9;
    float showcaseMetres=-1;
    bool reverse=false,freeze=false;
};
struct Projected {
    bool visible=false;V2 xy{};float depth=0;
};
Projected project(const Camera& cam,V3 point,float scale=900);
Basis poseFrame(const Track& t,const Pose& p,float time,float phase=0);
class Director {
    Fleet fleet;
    Geometry rotor,gates;
    std::array<Geometry,2> consoles;
    std::array<int,2> consolePaint{-1,-1},consoleModel{-1,-1};
    Mesh roller;
    int id=-1;
    std::vector<Actor> moving;
    void extras(Shot& shot,const Track& track);
    void lightGates(Shot& shot,const Track& track,const Race& race,float s);
    void exhaust(Shot& shot,const Track& track,const Craft& model,Basis body,const Pose& p,int ix,bool jetEnabled);
    void vapour(Shot& shot,const Track& t,const Pose& p,const Race& r,const ViewSpec& spec);
    void hover(Shot& shot,const Track& t,const Pose& p,V3 glow,float alpha);
    void compose(Shot& shot,const Track& track,const ViewSpec& spec,const Race* race,Pose p,const Settings& settings);
public:
    void install(const SetDesign& scene);
    void stage(Shot& shot,const Track& track,const ViewSpec& spec,const Settings& settings,const Race* race);
};
} // namespace tide
