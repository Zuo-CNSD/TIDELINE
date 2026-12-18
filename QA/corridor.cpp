#include "World.hpp"
#include <cassert>
#include <unordered_map>
using namespace tide;
struct Cell{
    Frame f;float s;
};
static int64_t key(int x,int z){return int64_t(x)*100000+z;}
static int bucket(float value){return int(std::floor(value/48.f));}
int main(){
    int fails=0;
    for(int id=0;id<4;++id){
        Track t(id);SetDesign scene;SetBuilder(t,scene).build("");
        auto& m=scene.mesh;
        std::unordered_map<int64_t,std::vector<Cell>> cells;
        for(float s=0;s<t.length;s+=2.6f){
            Frame f=t.at(s);
            cells[key(bucket(f.pos.x),bucket(f.pos.z))].push_back({f,s});
        }
        int contact=0,cc=0;
        std::vector<float> flagged;
        auto check=[&](V3 p,int type,int chunk,int vid){
            if(p.y<-1)return;
            for(int x=bucket(p.x-25);x<=bucket(p.x+25);++x)for(int z=bucket(p.z-25);z<=bucket(p.z+25);++z){
                auto it=cells.find(key(x,z));if(it==cells.end())continue;
                for(auto& item:it->second){
                    auto& f=item.f;
                    V3 v=p-f.pos;
                    if(std::abs(dot(f.fwd,v))>1.46f)continue;
                    float side=std::abs(dot(v,f.right));
                    if(side>f.half-.46f)continue;
                    float ht=dot(f.up,v);
                    if(ht<.35||ht>8.52f)continue;
                    bool unique=true;for(auto s:flagged)if(std::abs(s-item.s)<10)unique=false;
                    if(unique){
                        flagged.push_back(item.s);
                        if(flagged.size()<=15)printf("track %d s=%6.1f ht=%.2f x=%.2f width=%.2f  material %d  part %d vid %d\n",id,item.s,ht,side,f.half,type,chunk,vid);
                    }
                    ++contact;return;
                }
            }
        };
        for(auto& ch:m.parts){
            for(uint32_t i=ch.first;i<ch.first+ch.count;i+=3){
                for(int k=0;k<3;++k){
                    auto v=m.indices[i+k],v2=m.indices[i+(k+1)%3];
                    assert(v<m.vertices.size()&&v2<m.vertices.size());
                    auto&a=m.vertices[v];auto&b=m.vertices[v2];
                    assert(std::isfinite(a.p.x+a.p.y+a.p.z+a.n.x+a.n.y+a.n.z));
                    if(a.params.z==1||a.params.z==9||a.params.z==26)continue;
                    check(a.p,int(a.params.z),cc,v);
                    if(len2(a.p-b.p)<25||std::max(a.p.y,b.p.y)<.5f||std::min(a.p.y,b.p.y)>t.bounds.hi.y+26)continue;
                    int n=std::min(48,int(len(a.p-b.p)/3));
                    for(int j=1;j<n;j++)check(mix(a.p,b.p,float(j)/n),int(a.params.z),cc,v);
                }
            }
            ++cc;
        }
        printf("Route %d  | %.2f km | %zu vertices | %d triangle samples inside envelope in %zu zones\n",id,t.length/1000,m.vertices.size(),contact,flagged.size());
        fails+=contact>0;
    }
    return fails?1:0;
}
