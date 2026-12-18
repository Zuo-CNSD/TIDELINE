#pragma once
#include "Graphics.hpp"
#include "Track.hpp"
namespace tide {
struct alignas(16) SceneBlock {
    M4 vp,lightNear,lightFar,mirrorVP;
    V4 eyeTime,forwardLens,rightAspect,upNear,sunHaze,keyWet,skyAmbient,groundCourse;
    V4 fogRain,waterExposure,viewport,effects,motion,lens,focus;
};
struct Placed {
    const Geometry* geometry=nullptr;
    M4 transform;
    V4 fx{};
    V3 glow{.36f,.78f,1.f};
    bool shadow=true;
    bool alpha=false;
};
struct Shot {
    Camera cam;
    V3 target{},glow{.4f,.91f,1.f};
    float time=0,occlusion=0,speed=0,boost=0,turn=0,impact=0,flash=0;
    float rain=1.f,exposure=1.f;
    int filter=0;
    bool blur=true;
    std::vector<Placed> pieces;
    Mesh decals,fx;
};
struct WorldData {
    int course=0;
    V3 mid{};
    float extent=2000;
    Mesh mesh;
    Image sky;
};
struct RenderStats {int calls=0,tris=0,opaque=0,casters=0;};
class Renderer {
    std::string root;
    Program depthPass,solid,mirror,sky,ocean,refine,bloom,post,alpha;
    Texture skyMap,noiseMap,waveMap,deckMap,detailMap,stoneMap,alloyMap,decalMap,leavesMap;
    Geometry field,sea,overlay,additive;
    Target scene,mirrorTarget,enhanced,blur[4],nearMap,farMap;
    Quad screen;
    GLuint ubo=0;
    int w=0,h=0,quality=1,index=0;
    V3 levelCenter{};
    M4 staticLight;
    float levelRadius=1800;
    SceneBlock block;
    bool farDirty=true;
    void initSamplers();
    void renderShadow(const Shot& shot);
    void renderFar();
    void drawField(const Camera& camera,bool reflect=false);
    void camera(const Camera& camera);
    void sync();
    void bindings();
    void drawScene(const Shot& shot);
    void composite(const Shot& shot,GLuint target,int width,int height,int left,int bottom);
public:
    RenderStats stats;
    void init(const std::string& res);
    void resize(int width,int height,int q);
    void install(const WorldData& data);
    void boardTexture(const Image& image){decalMap.image(image,true,false);}
    void render(const Shot& shot,int width,int height,int q,GLuint target=0,int left=0,int bottom=0,bool pair=false);
    ~Renderer();
    int sceneWidth()const{return w;}
    int sceneHeight()const{return h;}
};
} // namespace tide
