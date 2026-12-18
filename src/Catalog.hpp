#pragma once
#include "Math.hpp"

namespace tide {
constexpr int circuits=4, chassis=4, palettes=13, grid=8, divisions=3;
constexpr int episodes=12,championPaint=8,firstChapterPaint=9;
constexpr int leagueScore[grid]={15,12,10,8,6,4,2,1};
enum class Mode:int {Cup, Race, Trial, Rush, Elimination, Duel};
inline constexpr const char *modeName[]={"巡回锦标赛","单站竞速","计时挑战","逐光试炼","末位淘汰","双人对决"};
inline constexpr const char *modeEn[]={"GRAND PRIX","QUICK RACE","TIME ATTACK","LIGHT RUN","ELIMINATION","LOCAL DUEL"};
inline constexpr const char *difficultyName[]={"新秀","职业","大师"};
inline constexpr const char *assistName[]={"自由操控","标准辅助","新手辅助"};
inline constexpr const char *cameraName[]={"追尾视角","广角跟随","艇首视角","驾驶舱"};
struct CourseInfo{
    const char *title,*english,*region,*weather,*tagline;
    int complexity;
    uint32_t color;
    float azimuth,elevation;  // direction of the key light
    V3 light,ambient,ground,fog,water;
    float haze,exposure,wet;
    V3 sun() const{return polar(azimuth*deg,elevation*deg);}
};
inline constexpr CourseInfo courses[circuits]={
    {"岚屿海湾","PELAGO BAY","南海群岛","晴空","沿着白色风车的影子，越过双拱跨海桥。",1,0x45eddf,
     42,27,{3.65f,3.18f,2.76f},{.38f,.55f,.74f},{.115f,.172f,.215f},{.41f,.68f,.89f},{.004f,.195f,.236f},.00053f,.94f,.15f},
    {"余晖港","SOL PORT","赤道外港","落日","落日穿过吊桥。留一格能量给最后的长直道。",2,0xff9850,
     14,7,{5.2f,2.26f,.87f},{.59f,.55f,.68f},{.33f,.19f,.17f},{.97f,.47f,.26f},{.052f,.081f,.12f},.00088f,1.09f,.52f},
    {"霓雨环城","NEON RAIN","第九城区","夜雨","穿行在霓虹与雨幕里，借尾流杀出连续发夹弯。",4,0xfe69a7,
     -40,46,{.57f,.84f,1.56f},{.17f,.26f,.48f},{.17f,.065f,.18f},{.059f,.101f,.21f},{.018f,.022f,.064f},.00145f,1.52f,1.f},
    {"极光裂湾","POLAR RIFT","北极冰架","极夜","跨越冰峡，在极光之下迎接最后一次爬升。",5,0xa7ecff,
     35,19,{1.98f,2.25f,3.08f},{.29f,.52f,.73f},{.13f,.28f,.35f},{.18f,.39f,.53f},{.019f,.082f,.14f},.00084f,1.2f,.43f}
};
struct HullSpec{
    const char *title,*english,*number,*className,*story;
    float speed,accel,agility,overdrive,grip;
    int paint;
};
inline constexpr HullSpec hulls[chassis]={
    {"游隼","FALCON","07","全能型","双体涵道，响应均衡。适合第一次出发。",106.f,1.04f,1.03f,1.f,1.03f,0},
    {"极燕","SWIFT","23","灵巧型","短轴距与外置翼尖，紧贴每一道弯心。",101.5f,1.17f,1.21f,.96f,1.16f,2},
    {"逆戟","ORCA","55","极速型","重型长舱，善用尾流与长直道的极速。",112.5f,.87f,.91f,1.04f,.91f,3},
    {"星鳐","MANTA","91","增压型","一体式三角翼，漂移释放更强劲的推力。",103.f,.97f,1.09f,1.23f,.97f,4}
};
struct Livery{
    const char *name;
    uint32_t primary,secondary,mark,glow;
};
inline constexpr Livery paints[palettes]={
    {"日冕白",0xf4f4ed,0xff431e,0x162533,0x58eaff},
    {"浪潮蓝",0x1555ed,0x28e7ff,0xf5f3fc,0x6ceeff},
    {"青柠",0xbaff22,0x171e33,0xecffe1,0x9dfc4a},
    {"炽红",0xe61828,0x18151c,0xffe9ce,0xff762d},
    {"青瓷",0x28e0d0,0x1c3446,0xeef9ff,0x50fbc8},
    {"曙光",0xffb50c,0x1b1e2c,0xffeddf,0xffb238},
    {"星云紫",0x6c40d9,0xff538e,0xe2daff,0xff76ee},
    {"蔷薇",0xff4f90,0xf4eeee,0x233150,0xff528a},
    {"冠军黑金",0x161b24,0xe6bb60,0xfff1cb,0xffc761},
    {"礁湖之蓝",0x0868a1,0x4effd3,0xf7fff1,0x35ecff},
    {"落日熔金",0xff7b27,0x351232,0xffde78,0xffc229},
    {"极夜电波",0x321781,0xff2787,0x54f0fd,0xe073ff},
    {"北辰微光",0xf2fbff,0x208dda,0x161b33,0x67ffee}
};
struct Pilot{ const char *name,*call; int hull,paint;float talent; };
inline constexpr Pilot lineup[grid]={
    {"你","YOU",0,0,1.f},{"凛","RIN",1,1,1.011f},{"雪鸮","OWL",3,4,.998f},
    {"夏野","NAT",2,5,.992f},{"洛可","ROCO",1,2,.985f},{"小满","MAN",3,7,.969f},
    {"炽舟","JUNO",2,3,.961f},{"遥","YAO",0,6,.945f}
};
struct Settings{
    int difficulty=0,assist=1,camera=0,quality=1;
    int music=54,sfx=76,master=78,shake=48,sensitivity=100;
    bool fullscreen=false,unitsMPH=false,autoThrottle=false,guide=true;
    bool showNames=true,rumble=true,showFPS=false,flash=true;
};
struct RaceChoice{
    Mode mode=Mode::Race;
    int course=0,hull=0,paint=0,level=1,laps=2;
    int episode=-1,guestHull=1,guestPaint=2;
    bool duel()const{return mode==Mode::Duel;}
    bool career()const{return episode>=0&&episode<episodes;}
    bool knockout()const{return mode==Mode::Elimination;}
    bool rolling()const{return mode==Mode::Trial||mode==Mode::Rush;}
    int participants()const{return rolling()?1:duel()?2:grid;}
};
} // namespace tide
