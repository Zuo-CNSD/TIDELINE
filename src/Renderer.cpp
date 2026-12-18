#include "Renderer.hpp"
#include <chrono>
#include <iostream>

namespace tide {
namespace {
void profile(const char *part){
    static const bool enabled=std::getenv("TIDE_PROFILE");
    if(!enabled)return;
    static auto now=std::chrono::steady_clock::now();
    glFinish();auto t=std::chrono::steady_clock::now();
    std::fprintf(stderr,"%-12s %7.1f ms\n",part,std::chrono::duration<float,std::milli>(t-now).count());now=t;
}
Mesh seaGrid(){
    Mesh m;
    constexpr int half=54;
    auto step=[](int t){float x=t/float(half);return x*(115+182*sq(x)+7550*sq(sq(sq(x))));};
    for(int iz=-half;iz<=half;iz++){
        for(int ix=-half;ix<=half;ix++){
            auto k=m.point({step(ix),0,step(iz)},Y,{});
            if(ix>-half&&iz>-half)m.face(k-2*half-2,k-1,k,k-2*half-1);
        }
    }
    return m;
}
}
void Renderer::init(const std::string& res){
    root=res;
    std::string path=root+"/Shaders";
    depthPass.init(path,"depth.vert","depth.frag");
    solid.init(path,"solid.vert","solid.frag");
    mirror.init(path,"solid.vert","mirror.frag");
    alpha.init(path,"solid.vert","alpha.frag");
    sky.init(path,"quad.vert","sky.frag");ocean.init(path,"ocean.vert","ocean.frag");
    refine.init(path,"quad.vert","refine.frag");
    bloom.init(path,"quad.vert","bloom.frag");
    post.init(path,"quad.vert","post.frag");
    checkGraphics("compile");
    glGenBuffers(1,&ubo);glBindBuffer(GL_UNIFORM_BUFFER,ubo);
    glBufferData(GL_UNIFORM_BUFFER,sizeof(block),nullptr,GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER,0,ubo);
    screen.init();sea.upload(seaGrid());
    path=root+"/Maps/";
    noiseMap.load(path+"noise.png");waveMap.load(path+"wave.png");
    deckMap.load(path+"deck.png");detailMap.load(path+"deck_detail.png");
    leavesMap.load(path+"leaves.png",true,false);
    stoneMap.load(path+"cliff.png");alloyMap.load(path+"alloy.png");
    if(std::filesystem::exists(path+"boards.png"))decalMap.load(path+"boards.png",true,false);
    else decalMap.image(Image(8,8,Pixel{233,235,238,255}));
    GLint extCount=0;glGetIntegerv(GL_NUM_EXTENSIONS,&extCount);
    for(int i=0;i<extCount;i++){
        const char *name=(const char*)glGetStringi(GL_EXTENSIONS,i);
        if(name&&std::strcmp(name,"GL_EXT_texture_filter_anisotropic")==0){
            GLfloat cap=1;glGetFloatv(0x84FF,&cap);
            for(auto* t:{&deckMap,&detailMap,&decalMap,&alloyMap}){t->bind();glTexParameterf(GL_TEXTURE_2D,0x84FE,std::min(8.f,cap));}
        }
    }
    initSamplers();checkGraphics("textures");
}
Renderer::~Renderer(){if(ubo)glDeleteBuffers(1,&ubo);}
void Renderer::initSamplers(){
    for(auto* program:{&solid,&mirror,&sky,&ocean,&refine,&post,&alpha}){
        program->use();
        program->set("skyMap",0);program->set("noiseMap",1);program->set("shadowNear",2);program->set("shadowFar",3);
    }
    solid.use();solid.set("deckMap",4);solid.set("detailMap",5);solid.set("stoneMap",6);solid.set("alloyMap",7);solid.set("decals",8);solid.set("leafMap",11);
    ocean.use();ocean.set("waveMap",9);ocean.set("reflectionMap",10);
    refine.use();refine.set("beautyMap",4);refine.set("depthMap",5);refine.set("surfaceMap",6);
    bloom.use();bloom.set("src",4);
    post.use();post.set("src",4);post.set("bloomMap",5);post.set("hazeMap",6);post.set("depthMap",7);
}
void Renderer::install(const WorldData& data){
    index=data.course;
    field.upload(data.mesh);levelCenter=data.mid;levelRadius=data.extent;
    if(data.sky.empty())skyMap.load(root+"/Maps/sky"+std::to_string(index)+".png");
    else skyMap.image(data.sky);
    skyMap.bind();glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    farDirty=true;
    checkGraphics("level");
}
void Renderer::resize(int width,int height,int q){
    q=clamp(q,0,2);int limit=std::array<int,3>{1210,1760,2880}[q];
    float scale=std::min(1.f,limit/float(std::max(width,1)));
    int newW=std::max(2,int(width*scale)),newH=std::max(2,int(height*scale));
    if(w==newW&&h==newH&&quality==q)return;
    w=newW;h=newH;
    if(quality!=q||nearMap.fbo==0){
        nearMap.shadow(std::array<int,3>{1024,1536,2560}[q]);
        farMap.shadow(std::array<int,3>{1536,2560,4096}[q]);farDirty=true;
    }
    quality=q;
    scene.init(w,h,true,q>0);enhanced.init(w,h);mirrorTarget.init(w/(q==2?2:3),h/(q==2?2:3),true);
    for(int i=0;i<4;i++){int down=i<2?4:8;blur[i].init(w/down,h/down);}
    checkGraphics("resize");
}
void Renderer::camera(const Camera& cam){
    block.vp=cam.vp;
    block.eyeTime={cam.eye,block.eyeTime.w};
    block.forwardLens={cam.fw,std::tan(cam.fov*.5f)};
    block.rightAspect={cam.right,cam.aspect};block.upNear={cam.up,cam.zn};
}
void Renderer::sync(){
    glBindBuffer(GL_UNIFORM_BUFFER,ubo);glBufferSubData(GL_UNIFORM_BUFFER,0,sizeof(block),&block);
}
void Renderer::bindings(){
    skyMap.bind(0);noiseMap.bind(1);nearMap.depth.bind(2);farMap.depth.bind(3);
    deckMap.bind(4);detailMap.bind(5);stoneMap.bind(6);alloyMap.bind(7);decalMap.bind(8);waveMap.bind(9);leavesMap.bind(11);
}
void Renderer::renderFar(){
    if(!farDirty)return;
    const V3 sun=courses[index].sun();
    float size=levelRadius*2.35f;
    staticLight=M4::ortho(size,size,1,size*2.3f)*M4::look(levelCenter+sun*size,-sun,Y);
    farMap.bind();glClear(GL_DEPTH_BUFFER_BIT);glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(1.45f,3.25f);
    depthPass.use();depthPass.set("mvp",staticLight);
    field.bind();
    for(auto& ch:field.parts)if(ch.shadow&&ch.range>=350.f)field.part(ch);
    glDisable(GL_POLYGON_OFFSET_FILL);farDirty=false;
}
void Renderer::renderShadow(const Shot& shot){
    V3 sun=courses[index].sun();
    float side=quality==2?245.f:192.f;
    const auto& cam=shot.cam;
    V3 center=cam.eye+cam.fw*std::min(57.f,side*.28f);
    V3 dx=norm(cross(-sun,Y)),dy=cross(dx,-sun);
    float pixel=side/nearMap.w;
    center-=dx*nearWrap(dot(dx,center),pixel)+dy*nearWrap(dot(dy,center),pixel);
    M4 matrix=M4::ortho(side,side,1,1024)*M4::look(center+sun*697.f,-sun,Y);
    block.lightNear=matrix;block.lightFar=staticLight;
    nearMap.bind();glClear(GL_DEPTH_BUFFER_BIT);glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(1.12f,1.15f);
    depthPass.use();depthPass.set("mvp",matrix);
    field.bind();
    for(const auto& ch:field.parts){
        if(!ch.shadow)continue;
        V3 d=ch.center-center;
        float r=side*.5f+ch.radius;
        if(std::abs(dot(dx,d))>r||std::abs(dot(dy,d))>r||dot(sun,d)<-136.f-ch.radius)continue;
        field.part(ch);stats.casters++;
    }
    for(const auto& item:shot.pieces)if(item.shadow&&item.geometry){
        depthPass.set("mvp",matrix*item.transform);item.geometry->draw();
    }
    glDisable(GL_POLYGON_OFFSET_FILL);
}
void Renderer::drawField(const Camera& cam,bool reflect){
    field.bind();
    for(auto& part:field.parts){
        if(reflect&&!part.reflect)continue;
        float far=part.range*(quality==0?.69f:1.f);
        if(reflect)far*=.64f;
        if(!cam.visible(part.center,part.radius,far))continue;
        field.part(part);
        stats.calls++;stats.tris+=part.count/3;
    }
}
void Renderer::drawScene(const Shot& shot){
    auto& cam=shot.cam;
    bindings();
    Camera reflected=cam;
    V3 flip{1,-1,1};reflected.look(cam.eye*flip,(cam.eye+cam.fw)*flip,cam.up*flip);
    block.mirrorVP=reflected.vp;
    if(quality>0){
        camera(reflected);sync();
        mirrorTarget.bind();glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        mirror.use();mirror.set("model",M4{});drawField(reflected,true);
        sky.use();screen.draw();
    }
    profile("mirror");camera(cam);sync();
    scene.bind();glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    solid.use();solid.set("model",M4{});solid.set("vehicleFX",V4{});solid.set("jetColor",shot.glow);
    drawField(cam);stats.opaque=stats.calls;
    for(const Placed& entry:shot.pieces)if(entry.geometry&&!entry.alpha){
        solid.set("model",entry.transform);
        solid.set("vehicleFX",entry.fx);solid.set("jetColor",entry.glow);
        entry.geometry->draw();stats.calls++;stats.tris+=entry.geometry->count/3;
    }
    mirrorTarget.color.bind(10);
    profile("solid");ocean.use();sea.draw();profile("ocean");
    sky.use();screen.draw();
    profile("sky");
    glDepthMask(GL_FALSE);glEnable(GL_BLEND);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    alpha.use();alpha.set("model",M4{});alpha.set("emissive",0);alpha.set("ghost",0.f);
    if(!shot.decals.indices.empty()){overlay.upload(shot.decals,true);overlay.draw();}
    for(const Placed& item:shot.pieces)if(item.geometry&&item.alpha){
        alpha.set("model",item.transform);alpha.set("ghost",item.fx.w);item.geometry->draw();
    }
    if(!shot.fx.indices.empty()){
        alpha.set("model",M4{});alpha.set("emissive",1);alpha.set("ghost",0.f);
        glBlendFunc(GL_ONE,GL_ONE);additive.upload(shot.fx,true);additive.draw();
    }
    glDisable(GL_BLEND);glDepthMask(GL_TRUE);
    if(quality>0){GLenum outputs[]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};glDrawBuffers(2,outputs);}
    glDisable(GL_DEPTH_TEST);profile("transparent");
    if(const char *out=std::getenv("TIDE_DIAG")){
        std::vector<float> pixels(w*h);glReadPixels(0,0,w,h,GL_DEPTH_COMPONENT,GL_FLOAT,pixels.data());
        Image z(w,h);
        for(int y=0;y<h;y++)for(int x=0;x<w;x++){
            float v=cam.zn/(1.00002f-pixels[y*w+x]);
            z.at(x,h-1-y)=toPixel(V3(sat(v/40.f),sat(v/200.f),sat(v/2000.f)));
        }
        z.save(std::string(out)+"-z.png");
        scene.read().save(std::string(out)+"-color.png");
    }
}
void Renderer::composite(const Shot& shot,GLuint target,int width,int height,int left,int bottom){
    const Texture* src=&scene.color;
    if(quality>0){
        enhanced.bind();
        refine.use();scene.color.bind(4);scene.depth.bind(5);scene.extra.bind(6);
        screen.draw();src=&enhanced.color;
    }
    profile("ssr");bloom.use();src->bind(4);
    blur[0].bind();bloom.set("filterPass",0);bloom.set("axis",V2(1.f/w,1.f/h));screen.draw();
    bloom.set("filterPass",1);
    auto pass=[&](int from,int to,V2 delta){
        blur[from].color.bind(4);blur[to].bind();bloom.set("axis",delta);screen.draw();
    };
    pass(0,1,{4.5f/w,0});pass(1,0,{0,4.5f/h});
    pass(0,2,{17.f/w,0});pass(2,3,{0,17.f/h});
    glBindFramebuffer(GL_FRAMEBUFFER,target);glViewport(left,bottom,width,height);
    profile("bloom");post.use();src->bind(4);blur[0].color.bind(5);blur[3].color.bind(6);scene.depth.bind(7);
    post.set("grade",shot.filter);screen.draw();profile("post");
}
void Renderer::render(const Shot& shot,int width,int height,int q,GLuint target,int left,int bottom,bool pair){
    int rw=width,rh=height;
    if(pair){
        // Both views reuse the same render buffers. Budget the same total
        // number of shaded pixels for horizontal and vertical splits.
        float budget=std::array<float,3>{1210,1760,2880}[clamp(q,0,2)];
        float scale=std::min(1.f,std::sqrt(.28125f*budget*budget/(width*float(height))));
        rw=std::max(2,int(width*scale));rh=std::max(2,int(height*scale));
    }
    resize(rw,rh,q);stats={};
    glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);glDisable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthMask(GL_TRUE);
    glClearColor(.054f,.102f,.156f,1.f);glClearDepth(1.);
    profile("begin");renderFar();profile("static");renderShadow(shot);profile("near");
    const auto& info=courses[index];
    block.eyeTime.w=shot.time;block.sunHaze={info.sun(),info.haze};block.keyWet={info.light,info.wet};
    block.skyAmbient={info.ambient,1};block.groundCourse={info.ground,float(index)};
    block.fogRain={info.fog,index==2?shot.rain:0.f};block.waterExposure={info.water,info.exposure*shot.exposure};
    block.viewport={1.f/w,1.f/h,1.f/nearMap.w,1.f/farMap.w};
    block.effects={shot.speed,shot.boost,shot.flash,float(quality)};
    block.motion={shot.blur?shot.speed:0.f,shot.blur?shot.boost:0.f,shot.turn,shot.impact};
    block.focus={shot.target,shot.occlusion};
    V4 clip=shot.cam.vp*V4(shot.cam.eye+info.sun()*4000,1);
    float x=clip.x/(std::abs(clip.w)+1e-5f),y=clip.y/(std::abs(clip.w)+1e-5f);
    block.lens={x*.5f+.5f,y*.5f+.5f,clip.w,(1-smooth(.91f,1.14f,std::max(std::abs(x),std::abs(y))))*(index==2?.1f:1.f)};
    drawScene(shot);composite(shot,target,width,height,left,bottom);
    glBindVertexArray(0);glUseProgram(0);glActiveTexture(GL_TEXTURE0);
}
} // namespace tide
