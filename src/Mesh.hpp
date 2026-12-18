#pragma once
#include "Math.hpp"
#include <functional>
#include <initializer_list>

namespace tide {
enum Surface:int {
    Plain,Deck,Cladding,Rock,Windows,Enamel,Board,Window,Grass,PadStripe,
    Carbon,Ice,Grooves,Tyre,Waterline,RoadSign,Jet,SoftGlow,Streak,ShadowInk,
    Ghost,Indicator,Hazard,Leaf,GlassTower,Steel,Grid,Heat,Wing,Digits
};
struct Material{
    V3 color;
    float glow=0.f,rough=.54f,metal=.05f;
    Surface style=Plain;
    float arg=0;
    constexpr Material():color(1){}
    constexpr Material(uint32_t hex,float rough=.54f,float metal=.05f,Surface style=Plain,float arg=0,float glow=0):
        color(rgb(hex)),glow(glow),rough(rough),metal(metal),style(style),arg(arg){}
    constexpr Material(V3 color,float rough=.54f,float metal=.05f,Surface style=Plain,float arg=0,float glow=0):
        color(color),glow(glow),rough(rough),metal(metal),style(style),arg(arg){}
    Material shade(float k)const{auto m=*this;m.color*=k;return m;}
    Material lit(float k)const{auto m=*this;m.glow=k;return m;}
    Material param(float a)const{auto m=*this;m.arg=a;return m;}
    Material effect(Surface s,float a=0)const{auto m=*this;m.style=s;m.arg=a;return m;}
};
inline Material lamp(uint32_t hex,float power=4.f){return Material(hex,.39f,.05f,Plain,0,power);}
struct Vertex {
    V3 p,n;
    V4 color;
    V2 uv;
    V4 params;
    Vertex()=default;
    Vertex(V3 pos,V3 normal,Material m,V2 uv={}):p(pos),n(normal),color(m.color,m.glow),uv(uv),
        params(m.rough,m.metal,float(m.style),m.arg){}
};
static_assert(sizeof(Vertex)==64);
struct Chunk {
    uint32_t first=0,count=0;
    V3 center{};
    float radius=0,range=5000.f;
    bool shadow=true,reflect=true;
    int tag=0;
};
struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    std::vector<Chunk> parts;
    size_t beginV=0,beginI=0;
    M4 matrix;
    void reserve(int verts,int inds){vertices.reserve(verts);indices.reserve(inds);}
    void clear(){vertices.clear();indices.clear();parts.clear();beginV=beginI=0;matrix={};}
    void close(float far=5000.f,bool shadow=true,bool reflect=true,int tag=0);
    uint32_t point(V3 p,V3 n,Material mat,V2 uv={});
    void tri(uint32_t a,uint32_t b,uint32_t c);
    void face(uint32_t a,uint32_t b,uint32_t c,uint32_t d);
    void tri(V3 a,V3 b,V3 c,Material m,V3 n={});
    void quad(V3 a,V3 b,V3 c,V3 d,Material m,V3 n={},V2 repeat={1,1},V2 origin={});
    void quadUV(V3 a,V3 b,V3 c,V3 d,Material m,V3 n,V2 ca,V2 cb,V2 cc,V2 cd);
    void block(V3 center,V3 x,V3 y,V3 z,Material m);
    void box(V3 center,V3 size,Material m){block(center,X*(size.x*.5f),Y*(size.y*.5f),Z*(size.z*.5f),m);}
    void bar(V3 a,V3 b,float width,float height,Material m,V3 up=Y);
    void cylinder(V3 a,V3 b,float r0,float r1,Material mat,int steps=12,bool caps=true,V3 bias=Y);
    void pipe(V3 a,V3 b,float radius,Material mat,int steps=8){cylinder(a,b,radius,radius,mat,steps);}
    void ring(V3 p,V3 right,V3 top,float radius,float width,float depth,Material mat,int steps=32,float start=0,float end=tau);
    void disk(V3 p,V3 right,V3 top,Material mat,int steps=24);
    void orb(V3 p,V3 radii,Material m,int segments=18,int lat=10,float low=-pi*.5f,float high=pi*.5f);
    void strip(V3 a,V3 b,V3 axis,Material mat);
    void billboard(V3 p,V3 x,V3 y,Material m,V2 repeat={1,1},V2 origin={});
    void append(const Mesh& src,const M4& transform);
    struct Scope{
        Mesh& mesh;M4 prev;
        Scope(Mesh& m,M4 next):mesh(m),prev(m.matrix){m.matrix=m.matrix*next;}
        ~Scope(){mesh.matrix=prev;}
        Scope(const Scope&)=delete;
    };
    [[nodiscard]] Scope transform(M4 m){return Scope(*this,m);}
};
inline V3 otherAxis(V3 normal,V3 hint){
    if(std::abs(dot(normal,hint))>.97f)hint=std::abs(normal.x)>.95f?Z:X;
    return norm(cross(normal,hint));
}
} // namespace tide
