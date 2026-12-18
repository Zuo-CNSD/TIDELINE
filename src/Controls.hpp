#pragma once
#include "Game.hpp"

namespace tide {
namespace hardware {
// macOS virtual key positions (layout independent).
enum Code { A=0,S=1,D=2,F=3,H=4,W=13,Q=12,E=14,R=15,C=8,V=9,B=11,J=38,K=40,L=37,U=32,Comma=43,Period=47,Slash=44,
    Plus=24,Minus=27,BracketR=30,BracketL=33,P=35,Enter=36,M=46,Tab=48,
    Space=49,Escape=53,KeypadPlus=69,KeypadEnter=76,KeypadMinus=78,
    Left=123,Right=124,Down=125,Up=126 };
}
struct PadInput{
    float x=0,y=0,pan=0,tilt=0,rt=0,lt=0;
    bool a=false,b=false,xButton=false,yButton=false,menu=false,view=false,l=false,r=false;
    bool left=false,right=false,up=false,down=false,leftClick=false,rightClick=false;
};
class Controls {
    std::array<bool,128> held{};
    PadInput prev,prevSecond;
    float nextRepeat=0;
    int lastDir=0;
    bool ignoreFirst=false;
public:
    bool shift=false;
    void clear(){held.fill(false);nextRepeat=0;lastDir=0;prev={};prevSecond={};ignoreFirst=true;shift=false;}
    bool key(Game& g,unsigned code,bool down,bool repeat=false);
    ControlState poll(Game& g,const PadInput& pad,float now,const PadInput& second={});
};
} // namespace tide
