#include "World.hpp"
#include "Ship.hpp"
#include <chrono>
using namespace tide;
int main(int argc,char**argv){
    try{
        int id=argc>1?atoi(argv[1]):0;int W=argc>2?atoi(argv[2]):1152;int H=W*9/16;int q=argc>3?atoi(argv[3]):1;
        std::string path=argc>4?argv[4]:"Build/first.png";float distance=argc>5?atof(argv[5]):0;
        auto start=std::chrono::steady_clock::now();
        auto lap=[&](const char* name){auto now=std::chrono::steady_clock::now();printf("%s %.3fs\n",name,std::chrono::duration<float>(now-start).count());start=now;fflush(stdout);};
        Offscreen gl;Renderer r;r.init("Resources");Target dst;dst.init(W,H,false,false,false);
        lap("device");Track t(id);SetDesign world;SetBuilder builder(t,world);builder.build("Resources");
        for(auto n:world.pieceSizes)printf(" %d",n);
        printf(" vertices, %zu tris, %zu batches\n",world.mesh.indices.size()/3,world.mesh.parts.size());
        lap("geometry");
        Geometry rotor;Mesh blades;rotors(blades);rotor.upload(blades);
        r.install(world);lap("world");
        Shot shot;shot.cam.fov=57*deg;shot.cam.aspect=float(W)/H;
        float s=distance;if(std::abs(distance)<1)s=t.length*distance;
        auto f=t.at(s);
        shot.cam.look(f.at(0,6.25f,-11.5f),t.at(s+27.f).at(0,1.75f),f.up);
        shot.target=f.at(0,1.7f);
        shot.occlusion=t.covered(s);
        for(auto actor:world.actors)if(actor.kind==ActorKind::Turbine){
            V3 x=norm(cross(Y,actor.direction));
            M4 mat=M4::linear(x,Y,actor.direction,actor.position)*M4::rot(Z,actor.phase)*M4::scale(V3(actor.size));
            shot.pieces.push_back({&rotor,mat});
        }
        Fleet fleet;
        if(argc>6){
            int hull=atoi(argv[6]);int paint=argc>7?atoi(argv[7]):hulls[hull].paint;
            auto& plane=fleet.get(hull,paint);
            Basis basis=f;basis.pos+=f.up*1.47f;
            shot.glow=plane.glow;
            shot.pieces.push_back({&plane.skin,basis.matrix(),{.85,0,0,0},plane.glow});
            int angle=argc>8?atoi(argv[8]):0;
            if(angle==1){shot.cam.fov=36*deg;shot.cam.look(basis.at(-7.45f,2.59f,6.51f),basis.at(0,.14f,-.18f),f.up);}
            if(angle==2){shot.cam.fov=36*deg;shot.cam.look(basis.at(6.33f,3.21f,-8.23f),basis.at(0,.02f,.13f),f.up);}
            if(angle==3){shot.cam.fov=39*deg;shot.cam.look(basis.at(0,12.2f,-1.3f),basis.at(0,0,.3f),f.fwd);}
            if(angle==4){shot.cam.fov=48*deg;shot.cam.look(basis.at(0,3.0f,-9.76f),basis.at(0,.23f,5.19f),f.up);}
        }
        r.render(shot,W,H,q,dst.fbo);checkGraphics("draw");glFinish();lap("image");
        printf("%d draws, %d visible, %d shadow, %d submitted tris\n",r.stats.calls,r.stats.opaque,r.stats.casters,r.stats.tris);
        auto im=dst.read();if(!im.save(path))return 2;lap("PNG");puts(path.c_str());
        return 0;
    }catch(const std::exception& e){fprintf(stderr,"FAILED: %s\n",e.what());return 1;}
}
