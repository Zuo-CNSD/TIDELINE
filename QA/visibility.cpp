#include "World.hpp"
#include <chrono>
using namespace tide;
int main(int argc,char**argv){
    int id=argc>1?atoi(argv[1]):1;
    float s=argc>2?atof(argv[2]):284;
    int W=672,H=378;
    Track t(id);SetDesign field;SetBuilder builder(t,field);builder.build("");
    auto& m=field.mesh;
    Camera cam;cam.fov=57*deg;cam.aspect=float(W)/H;
    Frame f=t.at(s);cam.look(f.at(0,6.25f,-11.5f),t.at(s+27).at(0,1.75),f.up);
    for(int i=0;i+1<int(m.vertices.size());++i){
        auto& v=m.vertices[i];
        if(v.params.z==float(Deck)&&v.uv.x==0&&len(v.p-f.pos)<30){
            V3 p=(v.p+m.vertices[i+1].p)*.5f;
            V4 q=cam.vp*V4(p,1);float yp=(1-q.y/q.w)*H/2;
            printf("%d  %.2f %.2f %.2f screen %.2f z %.3f\n",i,p.x,p.y,p.z,yp,q.w);
        }
    }
    Offscreen gl;Geometry geo;geo.upload(m);
    Target out;out.init(W,H,true,false,false);
    Program p;p.init("QA","simple.vert","simple.frag");p.use();p.set("mvp",cam.vp);glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);glDepthFunc(GL_LEQUAL);
    for(int k=0;k<3;k++){
        out.bind();glClearColor(.02,.06,.1,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        geo.bind();int n=0;
        for(auto &c:geo.parts){
            if(!cam.visible(c.center,c.radius,c.range))continue;
            if(k<2&&m.vertices[m.indices[c.first]].params.z!=float(Deck))continue;
            if(k==0)glDrawElements(GL_TRIANGLES,32*6,GL_UNSIGNED_INT,(void*)uintptr_t(c.first*4));else geo.part(c);
            ++n;
        }
        checkGraphics("flat");
        printf("%d calls\n",n);
        auto im=out.read();im.save(fmt("Build/flat%d.png",k));
    }
}
