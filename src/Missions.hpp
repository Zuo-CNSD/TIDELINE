#pragma once
#include "Race.hpp"
namespace tide {
enum class Test:int { Finish, Rank, TopSpeed, Drift, Surge, Ring, Streak, Boost, Air, Pass, Impacts, Time, Seconds, Charge, Perfect };
struct Goal{
    Test test=Test::Finish;
    int limit=1;
    float score(const Race& run)const;
    bool met(const Race& run)const;
    std::string title(bool mph=false)const;
    std::string result(const Race& run,bool mph=false)const;
};
struct Mission{
    const char* name;
    const char* host;
    const char* message;
    Mode mode;
    int level,laps;
    Goal goal[3];
    int check(const Race& run)const;
};
inline constexpr const char* chapters[]={"第一次离港","逆着余晖","雨幕来电","点亮北辰"};
inline constexpr Mission missions[episodes]={
    {"鸣笛出港","小满","检录完毕。过了第一座桥，向右看，那座白塔就是我们的起点。",Mode::Race,0,1,
     {{Test::Finish},{Test::Rank,3},{Test::Surge,6}}},
    {"浮标之间","小满","以前靠浮标给船领路。今天的金色光环是送给新车手的考题。",Mode::Rush,0,1,
     {{Test::Ring,12},{Test::Streak,6},{Test::Ring,24}}},
    {"借风过桥","小满","风机快转到迎风面了。抓住这一圈，把你的航迹留在海湾。",Mode::Trial,0,2,
     {{Test::Time,59},{Test::Time,50},{Test::Impacts,4}}},
    {"港口快线","夏野","长直道会让人忘记刹车。过桥前收一点，再追前面的艇。",Mode::Race,0,1,
     {{Test::Rank,5},{Test::TopSpeed,485},{Test::Pass,5}}},
    {"金色边界","夏野","第一轮灯响后，每十二秒就会少一个对手。别把能量用得太早。",Mode::Elimination,0,4,
     {{Test::Seconds,53},{Test::Rank,3},{Test::Boost,5}}},
    {"日落之前","夏野","晚班渡船要离港了。试试把一整圈压在暮色到来之前。",Mode::Trial,0,2,
     {{Test::Time,84},{Test::Time,70},{Test::Surge,23}}},
    {"九区灯阵","凛","雨把招牌照进了路面。盯住真正的灯环，别被倒影骗了。",Mode::Rush,0,1,
     {{Test::Ring,23},{Test::Streak,9},{Test::Ring,39}}},
    {"弯心电流","凛","最里面的弯道很窄。用漂移攒够能量，再从隧道出口加速。",Mode::Trial,0,2,
     {{Test::Drift,300},{Test::Time,80},{Test::Charge,2}}},
    {"最后的信号","凛","末位的识别灯会熄灭。把你的灯留到最后，去北边找雪鸮。",Mode::Elimination,1,4,
     {{Test::Rank,3},{Test::Rank,1},{Test::Impacts,4}}},
    {"冰面起飞","雪鸮","顺着冰脊上升。橙色箭头能让艇离开路面，在空中也能调整方向。",Mode::Trial,0,2,
     {{Test::Air,140},{Test::Surge,27},{Test::Time,91}}},
    {"星轨连线","雪鸮","每一座门都对应一颗星。穿过最后一道门，就能看到返航灯塔。",Mode::Rush,0,1,
     {{Test::Ring,30},{Test::Streak,12},{Test::Ring,48}}},
    {"北辰归航","雪鸮","四座灯塔同时亮起。这一次，轮到你把所有人带回终点。",Mode::Race,1,2,
     {{Test::Rank,1},{Test::TopSpeed,500},{Test::Impacts,6}}}
};
} // namespace tide
