#include "Track.hpp"
#include <iostream>
using namespace tide;
int main(){
 puts("<svg xmlns='http://www.w3.org/2000/svg' width='1400' height='410' viewBox='0 0 1400 410'><rect width='1400' height='410' fill='#142437'/>");
 for(int i=0;i<circuits;++i){
    Track t(i);float maxk=0,top=0,h=0,md=1000;int jumps=0;
    for(float s=0;s<t.length;s+=4){
        auto f=t.at(s);if(std::abs(f.k)>maxk)maxk=std::abs(f.k),top=s;
        h=std::max(h,std::abs(f.grade));
        for(float u=s+180;u<t.length&&u<s+t.length-180;u+=8){
            V3 q=f.pos-t.at(u).pos;md=std::min(md,len(q.xz()));
        }
    }
    for(auto p:t.pads)jumps+=p.jump;
    fprintf(stderr,"%d: %7.1fm  tightest r=%.1f at %.1fm  slope %.3f  nearest %.1f  bends %zu  pads %zu jumps %d rings %zu\n",i,t.length,1/maxk,top,h,md,t.turns.size(),t.pads.size(),jumps,t.rings.size());
    printf("<g transform='translate(%d 210)'><path stroke='#b5c4d5' stroke-width='5' fill='none' d='M",175+i*350);
    auto map=t.minimap(500);for(auto p:map)printf("%.1f %.1f ",p.x*300,p.y*300);puts("Z'/>");
    auto marker=[&](float s,const char* color,int r){V2 p=(t.at(s).pos.xz()-t.bounds.mid().xz())*(300/std::max(t.bounds.span().x,t.bounds.span().z));printf("<circle cx='%.2f' cy='%.2f' r='%d' fill='%s'/>",p.x,p.y,r,color);};
    for(auto &p:t.pads)marker(p.s,p.jump?"orange":"cyan",p.jump?5:3);
    for(auto &b:t.turns)if(std::abs(b.strength)>.008)marker(b.s,"red",3);
    marker(0,"#22ff66",7);puts("</g>");
 }
 puts("</svg>");
}
