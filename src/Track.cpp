#include "Track.hpp"
#include <cassert>
namespace tide {
namespace {
// Horizontal anchors in metres, height above sea level in the third column.
// At the seam the four courses all have a straight approach to the timing line.
std::vector<V3> anchors(int id){
    switch(id){
    case 0:return {
        {0,0,10},{0,245,9},{0,515,10},{90,720,15},{365,840,29},
        {575,945,50},{790,902,53},{910,680,27},{1095,610,13},
        {1340,730,12},{1520,685,12},{1690,475,18},{1650,200,43},
        {1460,36,55},{1155,83,26},{940,-12,13},{927,-235,9},
        {1055,-410,11},{1000,-576,16},{746,-705,22},{535,-685,23},
        {333,-552,17},{95,-555,10},{0,-395,9},{0,-210,10}
    };
    case 1:return {
        {0,0,23},{0,298,24},{0,510,29},{-120,766,69},{-356,933,77},
        {-552,1154,42},{-535,1434,21},{-392,1540,16},{-170,1510,20},
        {180,1315,35},{480,1320,68},{737,1519,86},{840,1730,100},
        {1084,1816,93},{1362,1647,66},{1375,1429,39},{1126,1224,25},
        {1040,1032,17},{1095,836,19},{1350,705,37},{1573,473,54},
        {1515,200,42},{1320,125,23},{1008,163,15},{870,12,12},
        {926,-230,21},{823,-514,43},{567,-630,59},{230,-622,36},
        {0,-506,21},{0,-237,23}
    };
    case 2:return {
        {0,0,35},{0,258,35},{0,549,37},{163,731,52},{511,755,83},
        {685,928,112},{630,1142,124},{357,1244,96},{42,1122,59},
        {-127,942,41},{-350,930,39},{-496,1074,41},{-480,1263,47},
        {-230,1490,82},{110,1610,111},{525,1596,120},{863,1424,82},
        {985,1152,45},{947,931,24},{1170,749,17},{1444,756,33},
        {1580,562,68},{1460,436,78},{1160,441,82},{980,334,68},
        {1000,120,52},{1220,-28,29},{1230,-239,28},{960,-344,38},
        {730,-244,46},{579,-71,51},{350,-90,53},{302,-321,30},
        {108,-492,19},{0,-350,32},{0,-161,35}
    };
    default:return {
        {0,0,48},{0,206,51},{0,492,85},{-132,747,127},{-411,804,131},
        {-645,666,88},{-692,445,54},{-906,306,41},{-1125,481,43},
        {-1090,885,90},{-797,1223,144},{-416,1260,161},{118,990,137},
        {479,964,81},{802,1151,48},{838,1415,32},{692,1548,26},
        {481,1435,19},{200,1422,14},{98,1624,21},{324,1853,47},
        {738,1929,103},{1124,1798,124},{1265,1475,101},{1119,1102,50},
        {1219,894,19},{1360,702,11},{1247,510,19},{994,523,30},
        {780,696,52},{560,597,67},{593,361,72},{839,248,91},
        {857,25,114},{679,-124,108},{390,-178,70},{284,-398,33},
        {62,-474,25},{0,-324,35},{0,-156,47}
    };
    }
}
std::vector<Feature> zones(int id){
    using S=Section;
    switch(id){
    case 0:return {{S::Bridge,.035,.118},{S::Park,.155,.21},{S::Canyon,.24,.366},{S::Hoops,.42,.47},{S::Canopy,.491,.544},{S::Viaduct,.58,.64},{S::Bridge,.715,.804},{S::Park,.86,.93}};
    case 1:return {{S::Hoops,.018,.06},{S::Bridge,.094,.198},{S::Park,.214,.286},{S::Canopy,.325,.37},{S::Viaduct,.374,.47},{S::Tube,.50,.568},{S::Park,.606,.67},{S::Bridge,.7,.779},{S::Canopy,.819,.866},{S::Hoops,.925,.957}};
    case 2:return {{S::Canopy,.025,.082},{S::Bridge,.125,.204},{S::Tube,.234,.31},{S::Hoops,.34,.39},{S::Viaduct,.405,.49},{S::Park,.512,.571},{S::Canopy,.577,.656},{S::Bridge,.672,.753},{S::Tube,.783,.84},{S::Hoops,.886,.96}};
    default:return {{S::Bridge,.03,.12},{S::Canyon,.125,.234},{S::Hoops,.24,.28},{S::Viaduct,.30,.374},{S::Tube,.39,.453},{S::Canyon,.463,.544},{S::Bridge,.55,.634},{S::Canyon,.65,.778},{S::Canopy,.803,.85},{S::Hoops,.90,.952}};
    }
}
V3 spline(const std::vector<V3>& a,int i,float t){
    int n=(int)a.size();
    const auto& p=a[(i+n-1)%n];const auto& q=a[i];
    const auto& r=a[(i+1)%n];const auto& s=a[(i+2)%n];
    V3 v=(p*cube(1-t)+q*(4-6*t*t+3*t*t*t)+r*(1+3*t+3*t*t-3*t*t*t)+s*cube(t))*(1.f/6);
    return {v.x,v.z,-v.y};
}
}
void Track::load(int index){
    id=clamp(index,0,circuits-1);auto a=anchors(id);features=zones(id);
    rows.clear();length=0;pads.clear();rings.clear();turns.clear();bounds={};
    std::vector<V3> path;
    std::vector<float> sd;
    constexpr int subdivisions=192;
    for(int i=0;i<int(a.size());++i){
        for(int j=0;j<subdivisions;++j){
            V3 p=spline(a,i,j/float(subdivisions));
            if(!path.empty())length+=len(p-path.back());
            sd.push_back(length);path.push_back(p);bounds.add(p);
        }
    }
    length+=len(path.back()-path[0]);sd.push_back(length);path.push_back(path[0]);
    count=(int)std::ceil(length/1.75f);step=length/count;inv=1/step;
    rows.resize(count+1);
    int ix=0;
    for(int i=0;i<count;i++){
        float s=i*step;
        while(ix+1<int(sd.size())-1 && s>sd[ix+1])++ix;
        rows[i].pos=mix(path[ix],path[ix+1],(s-sd[ix])/(sd[ix+1]-sd[ix]));
    }
    auto idx=[&](int x)->Frame&{return rows[(x+count)%count];};
    for(int i=0;i<count;++i){
        Frame& f=rows[i];
        f.fwd=norm(idx(i+3).pos-idx(i-3).pos);
        f.right=norm(cross(f.fwd,Y));f.up=cross(f.right,f.fwd);
        f.grade=f.fwd.y;
    }
    for(int i=0;i<count;++i){
        Frame& f=rows[i];
        f.k=dot(idx(i+4).fwd-idx(i-4).fwd,f.right)/(8*step);
        float bend=dot(idx(i+17).fwd-idx(i-17).fwd,f.right)/(34*step);
        float zone=i/(float)count;
        float bank=clamp(bend*44.f,-.41f,.41f);
        f.half=16.3f+1.64f*std::cos(tau*zone*5)+.85f*std::sin(tau*zone*9)+1.5f*smooth(.002f,.009f,std::abs(bend));
        if(index==2)f.half-=.4f;
        f.bank=clamp(bank,-(f.pos.y-2.4f)/f.half,(f.pos.y-2.4f)/f.half);
        f.lean(f.bank);
    }
    rows[count]=rows[0];
    // Place strips far enough apart for more than one viable line.
    Rand r(911+index*1031);
    int total=(int)(length/364.f);
    int side=1;
    for(int i=0;i<total;++i){
        float s=length*(i+.48f+(i?r.f(-.16f,.16f):.06f))/total;
        float bias=curve(s+123);
        if(std::abs(bias)>.0023f)side=bias>0?-1:1;
        else if(r.chance(.62f))side=-side;
        bool jump=i>0 && (i%5==2 || i%7==4) && std::abs(curve(s+65))<.0048f&&!in(s,Section::Tube,170)&&!in(s,Section::Canopy,140);
        float lane=i==0?0.f:(i%4==3?0.f:side*r.f(5.8f,9.8f));
        pads.push_back({s,lane,jump?4.8f:3.9f,jump});
    }
    if(std::none_of(pads.begin(),pads.end(),[](auto p){return p.jump;}))pads[0].jump=true;
    int nr=int(length/185);
    for(int i=0;i<nr;i++){
        float s=length*(i+.65f)/nr;
        float x=std::sin(i*1.21f+.3f)*7.8f+std::sin(i*.71f)*2.4f;
        if(i==0)x=0;
        for(const auto& p:pads)if(std::abs(s-p.s)<90)x=p.x;
        rings.push_back({s,x});
    }
    for(int i=0;i<count;i++){
        float ak=std::abs(rows[i].k);
        if(ak<.0028f||ak<=std::abs(idx(i-1).k)||ak<std::abs(idx(i+1).k))continue;
        if(!turns.empty()&&i*step-turns.back().s<135&&rows[i].k*turns.back().strength>0){
            if(ak<=std::abs(turns.back().strength))continue;
            turns.pop_back();
        }
        float angle=0;
        for(int j=-70;j<=70;j++)angle+=idx(i+j).k*step;
        turns.push_back({i*step,rows[i].k,angle});
    }
}
Frame Track::at(float s)const{
    float f=wrap(s,length)*inv;int i=clamp(int(f),0,count-1);float u=sat(f-i);
    const Frame &a=rows[i],&b=rows[i+1];
    Frame o;
    o.pos=mix(a.pos,b.pos,u);o.right=norm(mix(a.right,b.right,u));o.fwd=norm(mix(a.fwd,b.fwd,u));o.up=cross(o.right,o.fwd);
    o.k=lerp(a.k,b.k,u);o.grade=o.fwd.y;o.bank=lerp(a.bank,b.bank,u);o.half=lerp(a.half,b.half,u);
    return o;
}
float Track::curve(float s)const{
    float f=wrap(s,length)*inv;int i=clamp(int(f),0,count-1);
    return lerp(rows[i].k,rows[i+1].k,sat(f-i));
}
bool Track::in(float s,Section kind,float pad)const{
    float u=wrap(s,length)/length;
    for(auto ft:features)if(ft.type==kind&&u>ft.a-pad/length&&u<ft.b+pad/length)return true;
    return false;
}
float Track::ceiling(float s)const{
    if(in(s,Section::Tube,5))return 13.6f;
    if(in(s,Section::Canopy,5))return 14.9f;
    if(in(s,Section::Hoops,6))return 18;
    return 500;
}
float Track::covered(float s)const{
    float u=wrap(s,length);
    for(auto ft:features){
        if(ft.type!=Section::Tube&&ft.type!=Section::Canopy)continue;
        float d=std::min(u-ft.a*length,ft.b*length-u);
        if(d>-24)return smooth(-24,34,d)*(ft.type==Section::Canopy?.74f:1.f);
    }
    return 0;
}
const Pad* Track::nextPad(float s)const{
    float u=wrap(s,length);
    for(auto &p:pads)if(p.s>u)return &p;
    return &pads[0];
}
const Bend* Track::nextBend(float s)const{
    float u=wrap(s,length);
    for(auto &p:turns)if(p.s>u)return &p;
    return turns.empty()?nullptr:&turns[0];
}
float Track::clearance(V2 p,float cap)const{
    float d=cap*cap;
    for(int i=0;i<count;i+=8){V2 v=p-rows[i].pos.xz();d=std::min(d,dot(v,v));}
    return std::sqrt(d);
}
float Track::closest(V2 p)const{
    float d=1e30;int ix=0;
    for(int i=0;i<count;++i){V2 v=p-rows[i].pos.xz();float q=dot(v,v);if(q<d){d=q;ix=i;}}
    return ix*step;
}
std::vector<V2> Track::minimap(int n)const{
    std::vector<V2> map;map.reserve(n+1);
    V2 c=bounds.mid().xz();float k=1.f/std::max(bounds.span().x,bounds.span().z);
    for(int i=0;i<=n;i++)map.push_back((at(i*length/n).pos.xz()-c)*k);
    return map;
}
} // namespace tide
