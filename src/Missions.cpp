#include "Missions.hpp"
namespace tide {
float Goal::score(const Race& run)const{
    const auto& c=run.player();
    switch(test){
        case Test::Finish:return run.resultSet?1:0;
        case Test::Rank:return float(c.position);
        case Test::TopSpeed:return c.peak*3.6f;
        case Test::Drift:return c.driftMeters;
        case Test::Surge:return float(c.padCount);
        case Test::Ring:return float(run.collected);
        case Test::Streak:return float(run.highCombo);
        case Test::Boost:return c.boostSeconds;
        case Test::Air:return c.airMeters;
        case Test::Pass:return float(c.passed);
        case Test::Impacts:return float(c.hits);
        case Test::Time:return c.best;
        case Test::Seconds:return run.clock();
        case Test::Charge:return float(c.perfects);
        case Test::Perfect:return float(run.perfectLaunch);
    }
}
bool Goal::met(const Race& run)const{
    float value=score(run);
    if(test==Test::Time)return value>0&&value<=limit;
    if(test==Test::Rank||test==Test::Impacts)return value<=limit;
    return value>=limit;
}
std::string Goal::title(bool mph)const{
    switch(test){
        case Test::Finish:return "完成比赛";
        case Test::Rank:return limit==1?"获得冠军":fmt("进入前 %d 名",limit);
        case Test::TopSpeed:return fmt("极速达到 %d %s",mph?int(std::round(limit*.621371f)):limit,mph?"MPH":"KM/H");
        case Test::Drift:return fmt("累计漂移 %d 米",limit);
        case Test::Surge:return fmt("驶过 %d 条加速带",limit);
        case Test::Ring:return fmt("命中 %d 个光环",limit);
        case Test::Streak:return fmt("连续命中 %d 个光环",limit);
        case Test::Boost:return fmt("主动增压 %d 秒",limit);
        case Test::Air:return fmt("累计腾空 %d 米",limit);
        case Test::Pass:return fmt("超车 %d 次",limit);
        case Test::Impacts:return fmt("擦碰护栏不超过 %d 次",limit);
        case Test::Time:return fmt("单圈不超过 %d 秒",limit);
        case Test::Seconds:return fmt("坚持 %d 秒",limit);
        case Test::Charge:return fmt("完成 %d 次完美漂移",limit);
        case Test::Perfect:return "完美起步";
    }
}
std::string Goal::result(const Race& run,bool mph)const{
    float v=score(run);
    switch(test){
        case Test::Finish:return run.resultSet?"完赛":fmt("%.0f%%",run.progress()*100);
        case Test::Rank:return fmt("P%d",int(v));
        case Test::Time:return timerText(v);
        case Test::Air:case Test::Drift:return fmt("%d m",int(v));
        case Test::Boost:case Test::Seconds:return fmt("%.1f s",v);
        case Test::TopSpeed:return fmt("%.0f %s",mph?v*.621371f:v,mph?"MPH":"KM/H");
        default:return std::to_string(int(v));
    }
}
int Mission::check(const Race& run)const{
    if(!run.resultSet||!goal[0].met(run))return 0;
    return 1|(goal[1].met(run)?2:0)|(goal[2].met(run)?4:0);
}
} // namespace tide
