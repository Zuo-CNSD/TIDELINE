#include "Race.hpp"
#include <cassert>
#include <iostream>
using namespace tide;
void drive(int id,int pilot,int assist,int level,Mode m,int hull,bool dump){
    Settings settings;settings.assist=assist;
    Track t(id);
    RaceChoice choice={m,id,hull,0,level,1};
    Race race(t,choice);
    race.skipIntro();
    Car& self=race.cars[0];
    float peakX=0;int last=0;int airborne=0;
    for(int i=0;i<300*120&&race.phase!=Phase::Done;++i){
        Input in;
        if(race.phase==Phase::Run){
            if(pilot==0)in=race.autopilot(0,settings);
            if(pilot==1)in.gas=1;
            if(pilot==2){
                in.gas=1;float k=t.curve(self.s+34);float offset=self.x+self.lateral*.32f;
                if(offset>6||(k<-.0055f&&offset>1))in.turn=-1;
                if(offset<-6||(k>.0055f&&offset<-1))in.turn=1;
                if(std::abs(k)<.0035f)in.boost=true;
            }
        }else in.gas=race.stage>2.53f;
        race.step(in,settings);
        for(auto e:race.events)if(e.event==Event::Air)airborne++;
        race.events.clear();
        assert(std::isfinite(self.s)&&std::isfinite(self.heading)&&std::isfinite(self.speed));
        assert(self.speed<170.1f&&self.speed>=0);
        if(self.hits>last&&dump)printf("hit s %.1f t %.1f width %.1f x %.1f k %.3f v %.0f\n",self.s,race.clock(),t.at(self.s).half,self.x,t.curve(self.s),self.speed);
        last=self.hits;
        peakX=std::max(peakX,std::abs(self.x));
    }
    assert(race.resultSet&&self.completed==1);
    if(m==Mode::Trial){
        assert(race.newRecord.valid()&&race.recordReady);
        float err=0;
        for(size_t i=1;i<race.newRecord.frames.size();++i){
            auto& a=race.newRecord.frames[i-1];auto& b=race.newRecord.frames[i];
            assert(a.s<=b.s);err=std::max(err,std::abs(race.newRecord.delta(b.s,float(i)/20)));
        }
        assert(err<.08f);
    }
    for(int i=0;i<race.count();++i)for(int j=0;j<i;j++)assert(race.order[i]!=race.order[j]);
    if(m==Mode::Rush)assert(race.ringIndex==(int)t.rings.size());
    float leader=0;for(int i=1;i<race.count();i++)if(!leader||(race.cars[i].finish>0&&race.cars[i].finish<leader))leader=race.cars[i].finish;
    printf("c%d  %d-%d-%d-%d-%d  %6.2fs  %3.0fkm/h  P%d  hits %2d  maxX %4.1f  %2d/%zu strips +%d air  rings %d/%zu  AI %.1fs   drift %.1f  peak %.0f\n",id,pilot,assist,level,int(m),hull,race.resultTime,t.length*3.6f/race.resultTime,self.position,self.hits,peakX,self.padCount,t.pads.size(),airborne,race.collected,t.rings.size(),leader,self.driftMeters,self.peak*3.6f);
    if(dump){
        for(auto &r:race.cars)printf("  %d  rank %d  time %.2f gap %.2fm hits %d\n",r.pilot,r.position,r.finish,t.length-r.s,r.hits);
    }
}
int main(int argc,char **argv){
    if(argc>=7){drive(atoi(argv[1]),atoi(argv[2]),atoi(argv[3]),atoi(argv[4]),Mode(atoi(argv[5])),atoi(argv[6]),true);return 0;}
    for(int id=0;id<4;id++){
        for(int level=0;level<3;level++)drive(id,0,1,level,Mode::Race,0,false);
        for(int assist=0;assist<3;assist++)drive(id,1,assist,1,Mode::Race,0,false);
        drive(id,2,1,1,Mode::Race,0,false);
        drive(id,0,1,1,Mode::Trial,0,false);
        drive(id,0,1,1,Mode::Rush,0,false);
    }
}
