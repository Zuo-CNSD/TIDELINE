#include "Profile.hpp"
#include <chrono>
#include <ctime>
#include "Missions.hpp"
#include <bit>
#include <fstream>
#include <sstream>
#include <numeric>
#include <iomanip>

namespace tide {
std::array<int,grid> Championship::standings()const{
    std::array<int,grid> order;
    std::iota(order.begin(),order.end(),0);
    std::stable_sort(order.begin(),order.end(),[&](int a,int b){
        if(points[a]!=points[b])return points[a]>points[b];
        if(wins[a]!=wins[b])return wins[a]>wins[b];
        return tie[a]<tie[b];
    });return order;
}
int Championship::rank()const{
    auto r=standings();
    return int(std::find(r.begin(),r.end(),0)-r.begin())+1;
}
bool Championship::advance(const Race& race){
    if(!active||!race.resultSet||race.config.mode!=Mode::Cup||stage!=race.track.id||stage>=circuits)return false;
    for(int j=0;j<grid;j++){
        int pilot=race.order[j];points[pilot]+=leagueScore[j];wins[pilot]+=(j==0);tie[pilot]=j;
    }
    results[stage]=race.resultRank();
    if(++stage>=circuits)active=false;
    return true;
}
int Profile::medals()const{
    int count=0;for(auto& info:records)count+=info.rushMedal+info.trialMedal;
    return count;
}
int Profile::storyStars()const{
    int total=0;for(int goals:missions)total+=std::popcount(unsigned(goals));
    return total;
}
int Profile::frontier()const{
    int n=0;while(n<episodes&&completed(n))++n;return n;
}
bool Profile::unlocked(int index)const{
    if(index<0||index>=palettes)return false;
    if(index==championPaint)return goldPaint();
    if(index>=firstChapterPaint)return completed((index-firstChapterPaint)*3+2);
    return true;
}
std::string Profile::condition(int index)const{
    if(index==championPaint)return "赢得锦标赛或累计获得 16 颗挑战星";
    if(index>=firstChapterPaint&&index<palettes)return fmt("完成生涯航线第 %d 章",index-firstChapterPaint+1);
    return "";
}
void Profile::select(int h,int p){
    hull=clamp(h,0,chassis-1);paint=clamp(p,0,palettes-1);
    if(!unlocked(paint))paint=hulls[hull].paint;
}
bool Profile::finish(const Race& race){
    if(!race.resultSet||race.config.duel())return false;
    auto& info=records[race.track.id];const auto& ship=race.player();
    if(race.config.mode==Mode::Cup&&!cup.advance(race))return false;
    if(race.config.career())missions[race.config.episode]|=tide::missions[race.config.episode].check(race);
    ++starts;metres+=race.raceDistance;topSpeed=std::max(topSpeed,ship.peak);
    perfects+=race.perfectLaunch;drift+=ship.driftMeters;passes+=ship.passed;pads+=ship.padCount;
    if(race.count()>1){
        if(race.config.knockout()){
            int& best=survivalBest[race.track.id];if(!best||ship.position<best)best=ship.position;
        }
        victories+=ship.position==1;
        if(!race.config.knockout()&&(!info.bestPlace||ship.position<info.bestPlace))info.bestPlace=ship.position;
        if(!race.config.knockout()&&race.config.laps==2&&(!info.fastestRace||ship.finish<info.fastestRace))info.fastestRace=ship.finish;
        if(race.config.mode==Mode::Cup&&!cup.active){
            int place=cup.rank();auto& best=bestCup[cup.difficulty];
            if(!best||place<best)best=place;
            if(place==1)trophies++;
        }
    }else if(race.config.mode==Mode::Trial){
        info.trialMedal=std::max(race.medal(),info.trialMedal);
        if(!info.fastestLap||ship.best<info.fastestLap)info.fastestLap=ship.best;
    }else{
        info.rushMedal=std::max(race.medal(),info.rushMedal);
        info.rings=std::max(info.rings,race.collected);info.highScore=std::max(race.score,info.highScore);
    }
    ++info.passes;
    return true;
}
namespace {
using File=std::filesystem::path;
uint32_t checksum(std::string_view s){
    uint32_t h=2166136261u;
    for(unsigned char c:s){h=(h^c)*16777619u;}
    return h;
}
bool store(const File& file,const std::string& body){
    if(body.empty()||file.parent_path().empty())return false;
    std::error_code ec;
    std::filesystem::create_directories(file.parent_path(),ec);if(ec)return false;
    auto tmp=file;tmp+=".tmp";
    std::ofstream output(tmp,std::ios::binary|std::ios::trunc);if(!output)return false;
    output<<checksum(body)<<'\n'<<body;output.close();
    if(!output)return false;
    std::filesystem::rename(tmp,file,ec);return !ec;
}
std::string load(const File& file,size_t maximum){
    std::error_code ec;
    if(std::filesystem::file_size(file,ec)>maximum||ec)return {};
    std::ifstream input(file,std::ios::binary);
    uint32_t value;if(!(input>>value)||input.get()!='\n')return {};
    std::string body((std::istreambuf_iterator<char>(input)),{});
    if(checksum(body)!=value)return {};
    return body;
}
template<class F>void eachValue(Profile& p,F f){
    auto& s=p.settings;
    f(p.hull);f(p.paint);f(p.course);f(p.laps);
    f(p.starts);f(p.victories);f(p.perfects);f(p.passes);f(p.pads);f(p.trophies);
    f(p.metres);f(p.topSpeed);f(p.drift);f(p.trained);
    f(s.difficulty);f(s.assist);f(s.camera);f(s.quality);
    f(s.music);f(s.sfx);f(s.master);f(s.shake);f(s.sensitivity);
    f(s.fullscreen);f(s.unitsMPH);f(s.autoThrottle);f(s.guide);
    f(s.showNames);f(s.rumble);f(s.showFPS);f(s.flash);
    auto& c=p.cup;
    f(c.active);f(c.stage);f(c.difficulty);f(c.hull);f(c.paint);
    for(int& v:c.points)f(v);
    for(int& v:c.wins)f(v);
    for(int& v:c.tie)f(v);
    for(int& v:c.results)f(v);
    for(int& v:p.bestCup)f(v);
    for(auto& i:p.records){
        f(i.bestPlace);f(i.highScore);f(i.rings);f(i.trialMedal);f(i.rushMedal);f(i.passes);f(i.fastestLap);f(i.fastestRace);
    }
}
}
bool SaveData::exists()const{
    std::error_code ec;return std::filesystem::exists(directory/"profile.dat",ec);
}
bool SaveData::write(const Profile& profile)const{
    std::ostringstream out;out<<"TIDELINE.2\n"<<std::setprecision(9);
    auto state=profile;
    eachValue(state,[&](auto item){out<<item<<' ';});
    for(int mask:state.missions)out<<mask<<' ';
    for(int p:state.survivalBest)out<<p<<' ';
    return store(directory/"profile.dat",out.str());
}
bool SaveData::read(Profile& profile)const{
    auto text=load(directory/"profile.dat",16384);
    if(text.empty())return false;
    Profile temp;std::istringstream in(text);std::string header;
    if(!(in>>header)||(header!="TIDELINE.1"&&header!="TIDELINE.2"))return false;
    eachValue(temp,[&](auto& item){in>>item;});
    if(!in)return false;
    if(header=="TIDELINE.2"){
        bool blocked=false;
        for(auto& m:temp.missions){
            if(!(in>>m)||m<0||m>7||(m&&(!(m&1)||blocked)))return false;
            if(!m)blocked=true;
        }
        for(auto& best:temp.survivalBest)if(!(in>>best)||best<0||best>grid)return false;
    }
    auto& s=temp.settings;auto& c=temp.cup;
    if(temp.course<0||temp.course>=circuits||temp.laps<1||temp.laps>5)return false;
    if(s.assist<0||s.assist>2||s.quality<0||s.quality>2||s.camera<0||s.camera>3||s.difficulty<0||s.difficulty>2)return false;
    if(c.stage<0||c.stage>circuits||(c.active&&c.stage==circuits)||c.difficulty<0||c.difficulty>2)return false;
    if(c.hull<0||c.hull>=chassis||c.paint<0||c.paint>=palettes)return false;
    for(auto& v:temp.records)if(v.trialMedal<0||v.trialMedal>3||v.rushMedal<0||v.rushMedal>3||v.bestPlace<0||v.bestPlace>grid)return false;
    s.master=clamp(s.master,0,100);s.sfx=clamp(s.sfx,0,100);s.music=clamp(s.music,0,100);
    s.shake=clamp(s.shake,0,100);s.sensitivity=clamp(s.sensitivity,60,150);
    temp.select(temp.hull,temp.paint);
    profile=temp;return true;
}
bool SaveData::record(const LapRecord& lap)const{
    static_assert(sizeof(Pose)==13*sizeof(float));
    if(!lap.valid()||lap.course<0||lap.course>=circuits||lap.frames.size()>72000)return false;
    std::string body="TL.GHOST.1\n";
    auto add=[&](auto value){body.append((const char*)&value,sizeof(value));};
    add(lap.course);add(lap.hull);add(lap.paint);add(lap.seconds);
    uint32_t n=uint32_t(lap.frames.size());add(n);
    body.append((const char*)lap.frames.data(),n*sizeof(Pose));
    return store(directory/fmt("course_%02d.tlg",lap.course+1),body);
}
LapRecord SaveData::loadGhost(int course,float length)const{
    auto bytes=load(directory/fmt("course_%02d.tlg",course+1),4100000);
    const std::string magic="TL.GHOST.1\n";size_t pos=magic.size();
    if(!bytes.starts_with(magic)||bytes.size()<pos+20)return {};
    auto read=[&](auto& value){std::memcpy(&value,bytes.data()+pos,sizeof(value));pos+=sizeof(value);};
    LapRecord record;uint32_t count=0;
    read(record.course);read(record.hull);read(record.paint);read(record.seconds);read(count);
    if(record.course!=course||record.paint<0||record.paint>=palettes||record.hull<0||record.hull>=chassis)return {};
    if(!std::isfinite(record.seconds)||record.seconds<10||count>72000||count<20||bytes.size()!=pos+count*sizeof(Pose))return {};
    if(std::abs(record.seconds*samplesPerSec-count)>3.f)return {};
    record.frames.resize(count);std::memcpy(record.frames.data(),bytes.data()+pos,sizeof(Pose)*count);
    float prev=-1;
    for(auto& p:record.frames){
        if(!std::isfinite(p.s+p.x+p.y+p.speed+p.yaw+p.roll+p.pitch+p.boost+p.thrust+p.drift+p.brake+p.contact+p.draft))return {};
        if(p.s<prev||p.s>length+.1f||std::abs(p.x)>24||p.y>11||p.y<0||p.speed<0||p.speed>200)return {};
        prev=p.s;
    }
    if(std::abs(length-prev)>.5f)return {};
    return record;
}

namespace {
constexpr std::string_view replaySignature="TL.REPLAY.1\n";
constexpr unsigned maxFrames=samplesPerSec*180+1;
File archiveFile(const File& path,int slot){
    return path/"Replays"/fmt("race-%02d.tlr",slot+1);
}
struct Decoder{
    std::string_view bytes;
    template<class T>bool take(T& value){
        static_assert(std::is_trivially_copyable_v<T>);
        if(bytes.size()<sizeof(value))return false;
        std::memcpy(&value,bytes.data(),sizeof(value));bytes.remove_prefix(sizeof(value));
        return true;
    }
};
bool decodeFilm(const std::string& bytes,ReplayInfo& film,Race* race){
    if(!bytes.starts_with(replaySignature))return false;
    Decoder d{std::string_view(bytes).substr(replaySignature.size())};
    auto& s=film.setup;
    uint32_t count;
    if(!d.take(film.saved)||!d.take(s.mode)||!d.take(s.course)||!d.take(s.hull)||!d.take(s.paint)||!d.take(s.level)
        ||!d.take(s.laps)||!d.take(s.episode)||!d.take(s.guestHull)||!d.take(s.guestPaint)
        ||!d.take(film.place)||!d.take(film.stamp)||!d.take(count))return false;
    if(film.saved<0||film.saved>32503680000000LL||int(s.mode)<0||int(s.mode)>int(Mode::Duel)
        ||s.course<0||s.course>=circuits||s.level<0||s.level>=divisions||s.laps<1||s.laps>5
        ||s.episode< -1||s.episode>=episodes||s.hull<0||s.hull>=chassis||s.paint<0||s.paint>=palettes
        ||s.guestHull<0||s.guestHull>=chassis||s.guestPaint<0||s.guestPaint>=palettes
        ||!std::isfinite(film.stamp)||film.stamp<.1f||film.stamp>604800.f||count<2||count>maxFrames
        ||film.place<0||film.place>s.participants())return false;
    if(race&&(race->track.id!=s.course||race->config.participants()!=s.participants()))return false;
    for(int i=0;i<s.participants();++i){
        int hull,paint;float cut;
        if(!d.take(hull)||!d.take(paint)||!d.take(cut)||hull<0||hull>=chassis||paint<0||paint>=palettes
            ||!std::isfinite(cut)||cut<0||cut>100.f)return false;
        if(race){
            auto& c=race->cars[i];c.hull=hull;c.paint=paint;c.cutAt=cut;
            if(cut>0)++race->retired;
        }
    }
    if(d.bytes.size()!=count*(sizeof(float)+s.participants()*sizeof(Pose)))return false;
    float previous=-1;
    for(uint32_t i=0;i<count;++i){
        ReplayFrame f;
        if(!d.take(f.time)||!std::isfinite(f.time)||f.time<0||f.time<=previous||f.time>604830.f)return false;
        if(i==0)film.from=f.time;
        previous=film.to=f.time;
        for(int k=0;k<s.participants();k++){
            auto& p=f.poses[k];
            if(!d.take(p)||!std::isfinite(p.s+p.x+p.y+p.speed+p.yaw+p.roll+p.pitch+p.boost+p.thrust+p.drift+p.brake+p.contact+p.draft)
                ||p.s< -65||p.s>125000||std::abs(p.x)>25||p.y<0||p.y>16||p.speed<0||p.speed>202
                ||std::abs(p.yaw)>2||std::abs(p.roll)>2||std::abs(p.pitch)>2
                ||std::abs(p.boost)>2||std::abs(p.thrust)>2||std::abs(p.drift)>2||std::abs(p.brake)>2
                ||std::abs(p.contact)>2||std::abs(p.draft)>2)return false;
        }
        if(race)race->replay.push_back(f);
    }
    return d.bytes.empty()&&film.to-film.from<=180.1f&&film.to+.1f>=film.stamp&&film.to-film.stamp<=28.4f;
}
}
std::string ReplayInfo::date()const{
    std::time_t secs=saved/1000;std::tm local{};
    if(!localtime_r(&secs,&local))return "";
    return fmt("%02d.%02d   %02d:%02d",1+local.tm_mon,local.tm_mday,local.tm_hour,local.tm_min);
}
std::vector<ReplayInfo> SaveData::library()const{
    std::vector<ReplayInfo> list;
    for(int i=0;i<replaySlots;i++){
        ReplayInfo film;film.slot=i;
        if(decodeFilm(load(archiveFile(directory,i),1600000),film,nullptr))list.push_back(film);
    }
    std::sort(list.begin(),list.end(),[](auto& a,auto& b){return a.saved>b.saved;});
    return list;
}
bool SaveData::remember(const Race& r)const{
    if(!r.resultSet||r.replay.size()<2||r.replay.size()>maxFrames)return false;
    auto list=library();
    int slot=0;
    if(list.size()==replaySlots)slot=list.back().slot;
    else{
        std::array<bool,replaySlots> used{};
        for(auto& f:list)used[f.slot]=true;
        while(used[slot])slot++;
    }
    const auto& s=r.config;
    int64_t now=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    if(!list.empty())now=std::max(now,list.front().saved+1);
    std::string bytes(replaySignature);
    bytes.reserve(256+r.replay.size()*(sizeof(float)+r.count()*sizeof(Pose)));
    auto add=[&](auto value){bytes.append(reinterpret_cast<const char*>(&value),sizeof(value));};
    add(now);add(s.mode);add(s.course);add(s.hull);add(s.paint);add(s.level);add(s.laps);add(s.episode);add(s.guestHull);add(s.guestPaint);
    add(s.duel()?r.winner()+1:r.resultRank());add(r.resultTime);add(uint32_t(r.replay.size()));
    for(int i=0;i<r.count();i++){auto& c=r.cars[i];add(c.hull);add(c.paint);add(c.cutAt);}
    for(auto& f:r.replay){
        add(f.time);
        bytes.append(reinterpret_cast<const char*>(f.poses.data()),r.count()*sizeof(Pose));
    }
    ReplayInfo check;
    if(!decodeFilm(bytes,check,nullptr))return false;
    return store(archiveFile(directory,slot),bytes);
}
std::unique_ptr<Race> SaveData::restore(const ReplayInfo& film,const Track& track)const{
    if(film.slot<0||film.slot>=replaySlots||track.id!=film.setup.course)return {};
    auto bytes=load(archiveFile(directory,film.slot),1600000);
    auto race=std::make_unique<Race>(track,film.setup);
    ReplayInfo read;
    if(!decodeFilm(bytes,read,race.get())||read.saved!=film.saved)return {};
    race->phase=Phase::Done;race->resultSet=true;race->resultTime=read.stamp;race->elapsed=read.to;
    race->sceneTime=read.to+7.6f;
    if(film.setup.mode==Mode::Rush)std::fill(race->ringStates.begin(),race->ringStates.end(),1);
    return race;
}
} // namespace tide
