#pragma once
#include "Renderer.hpp"
#include <memory>
namespace tide {
struct Nozzle {
    V3 pos;
    float width,height;
};
struct Airframe {
    Mesh mesh;
    std::vector<Nozzle> jets;
    V3 wingtip;
    V3 canopy;
};
Airframe fabricate(int hull,int paint,bool near=true);
Mesh cockpitShell(int hull,int paint);
struct Craft {
    Geometry skin;
    std::vector<Nozzle> jets;
    V3 wingtip;
    V3 canopy;
    V3 glow;
    void init(int hull,int paint,bool near);
};
class Fleet {
    std::array<std::unique_ptr<Craft>,chassis*palettes*2> hangar;
public:
    const Craft& get(int hull,int paint,bool near=true);
    void reset(){for(auto& entry:hangar)entry.reset();}
};
} // namespace tide
