#pragma once
#include "Catalog.hpp"

namespace tide {
struct Frame:Basis{
    float k=0,bank=0,half=17,grade=0;
    V3 road(float x=0,float y=0)const{return at(x,y);}
};
enum class Section:int {Canopy,Tube,Bridge,Viaduct,Hoops,Canyon,Park};
struct Feature{Section type;float a,b;bool has(float u)const{return u>a&&u<b;}};
struct Pad{float s=0,x=0,half=3.75f;bool jump=false;};
struct Ring{float s=0,x=0;};
struct Bend{float s=0,strength=0,angle=0;};
class Track{
    std::vector<Frame> rows;
public:
    int id=0,count=0;
    float length=1,step=1,inv=1;
    Bounds bounds;
    std::vector<Pad> pads;
    std::vector<Feature> features;
    std::vector<Ring> rings;
    std::vector<Bend> turns;
    explicit Track(int index=0){load(index);}
    void load(int index);
    Frame at(float s)const;
    float curve(float s)const;
    float ceiling(float s)const;
    bool in(float s,Section kind,float pad=0.f)const;
    float covered(float s)const;
    float signedGap(float a,float b)const{return nearWrap(a-b,length);}
    const CourseInfo& info()const{return courses[id];}
    float lapT()const{return length/100;}
    const Pad* nextPad(float s)const;
    const Bend* nextBend(float s)const;
    float clearance(V2 p,float cap=500.f)const;
    float closest(V2 p)const;
    std::vector<V2> minimap(int n=220)const;
};
} // namespace tide
