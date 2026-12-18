#pragma once
#include "Race.hpp"
#include <filesystem>

namespace tide {
struct Championship{
    bool active=false;
    int stage=0,difficulty=0,hull=0,paint=0;
    std::array<int,grid> points{},wins{},tie{};
    std::array<int,circuits> results{};
    std::array<int,grid> standings()const;
    int rank()const;
    bool advance(const Race& race);
};
struct CourseRecord{
    int bestPlace=0,highScore=0,rings=0,trialMedal=0,rushMedal=0,passes=0;
    float fastestLap=0,fastestRace=0;
};
struct Profile{
    int hull=0,paint=0,course=0,laps=2;
    int starts=0,victories=0,perfects=0,passes=0,pads=0,trophies=0;
    float metres=0,topSpeed=0,drift=0;
    bool trained=false;
    Settings settings{};
    Championship cup;
    std::array<int,3> bestCup{};
    std::array<CourseRecord,circuits> records;
    std::array<int,episodes> missions{};
    std::array<int,circuits> survivalBest{};
    int medals()const;
    int storyStars()const;
    int frontier()const;
    bool completed(int id)const{return id>=0&&id<episodes&&(missions[id]&1);}
    bool open(int id)const{return id==0||(id<episodes&&completed(id-1));}
    bool unlocked(int index)const;
    std::string condition(int index)const;
    bool goldPaint()const{return trophies>0||medals()>=16;}
    void select(int h,int p);
    bool finish(const Race& race);
};
inline constexpr int replaySlots=6;
struct ReplayInfo{
    int slot=-1;
    int64_t saved=0;
    RaceChoice setup;
    int place=0;
    float stamp=0,from=0,to=0;
    std::string date()const;
};
class SaveData{
    std::filesystem::path directory;
public:
    explicit SaveData(std::filesystem::path path):directory(std::move(path)){}
    bool read(Profile& profile)const;
    bool write(const Profile& profile)const;
    bool exists()const;
    bool remember(const Race& race)const;
    std::vector<ReplayInfo> library()const;
    std::unique_ptr<Race> restore(const ReplayInfo& film,const Track& track)const;
    bool record(const LapRecord& lap)const;
    LapRecord loadGhost(int course,float length)const;
    const std::filesystem::path& folder()const{return directory;}
};
} // namespace tide
