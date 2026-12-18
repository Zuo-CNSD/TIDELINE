#include "Controls.hpp"
namespace tide {
namespace {
float axis(float v,float margin=.12f){
    float n=sat((std::abs(v)-margin)/(1.f-margin));
    return sign(v)*n*(.66f+.34f*n);
}
}
bool Controls::key(Game& g,unsigned code,bool down,bool repeat){
    using namespace hardware;
    if(code>=held.size())return false;
    held[code]=down;if(!down)return true;
    g.controllerMode=false;
    bool arrow=code==Up||code==W||code==Down||code==S||code==Left||code==A||code==Right||code==D;
    if(repeat&&(!arrow&&code!=BracketL&&code!=BracketR))return true;
    if(arrow&&(g.page==Page::Run||g.page==Page::Photo))return true;
    if(arrow&&g.page==Page::Hangar&&(code==A||code==D||code==W||code==S))return true;
    switch(code){
    case W:case Up:g.navigate(Key::Up);break;
    case S:case Down:g.navigate(Key::Down);break;
    case A:case Left:g.navigate(Key::Left);break;
    case D:case Right:g.navigate(Key::Right);break;
    case Enter:case KeypadEnter:g.navigate(Key::Confirm);break;
    case Escape:g.navigate(Key::Cancel);break;
    case Space:g.navigate(Key::Quick);break;
    case C:g.navigate(Key::Perspective);break;
    case L:if(g.running()&&g.choice.duel())g.navigate(Key::GuestCamera);else return false;break;
    case J:case K:case U:case Comma:case Period:case Slash:return g.running()&&g.choice.duel();
    case P:g.navigate(Key::Photo);break;
    case V:g.navigate(Key::Tour);break;
    case B:g.navigate(Key::Archive);break;
    case R:g.navigate(Key::Restart);break;
    case F:g.navigate(Key::Full);break;
    case H:g.navigate(Key::Help);break;
    case M:g.navigate(Key::Sound);break;
    case Tab:g.navigate(Key::Hide);break;
    case Q:g.navigate(Key::Previous);break;
    case E:g.navigate(Key::Next);break;
    case BracketL:g.navigate(Key::Slower);break;
    case BracketR:g.navigate(Key::Faster);break;
    case Plus:case KeypadPlus:case Minus:case KeypadMinus:break;
    default:return false;
    }
    return true;
}
ControlState Controls::poll(Game& g,const PadInput& p,float now,const PadInput& second){
    using namespace hardware;
    auto send=[&](Key k){g.controllerMode=true;g.navigate(k);};
    bool photo=g.page==Page::Photo,live=g.page==Page::Run;
    bool drive=live&&g.race&&g.race->phase!=Phase::Intro&&g.race->phase!=Phase::Coast;
    bool local=live&&g.choice.duel();
    if(ignoreFirst){prev=p;prevSecond=second;ignoreFirst=false;}
    float x=axis(p.x),pan=axis(p.pan),tilt=axis(p.tilt);
    if(std::abs(x)>.08f||std::abs(p.y)>.31f||p.rt>.18f||p.lt>.18f||
        std::abs(pan)>.1f||std::abs(tilt)>.1f||p.xButton||p.l)g.controllerMode=true;
    int dir=0;
    if(!live&&!photo){
        bool up=p.up||p.y>.57f,down=p.down||p.y<-.57f,left=p.left||p.x<-.6f,right=p.right||p.x>.6f;
        dir=up?1:down?2:left?3:right?4:0;
    }
    if((local||(g.page==Page::Paused&&g.choice.duel()))&&second.menu&&!prevSecond.menu)send(Key::Pause);
    else if(local&&second.yButton&&!prevSecond.yButton)send(Key::GuestCamera);
    else if(p.menu&&!prev.menu)send(Key::Pause);
    else if(p.b&&!prev.b)send(live?Key::Restart:Key::Cancel);
    else if(p.a&&!prev.a&&!drive)send(Key::Confirm);
    else if(p.yButton&&!prev.yButton)send(local&&!g.secondController?Key::GuestCamera:
        live||photo||g.page==Page::Replay||g.page==Page::Tour?Key::Perspective:Key::Help);
    else if(p.view&&!prev.view)send(Key::Photo);
    else if(p.rightClick&&!prev.rightClick)send(live?Key::Photo:photo?Key::Reset:g.page==Page::Home?Key::Archive:Key::Hide);
    else if(live&&((p.up&&!prev.up)||(p.right&&!prev.right)||(p.down&&!prev.down)||(p.left&&!prev.left)))send(Key::Hide);
    else if(!live&&p.l&&!prev.l)send(Key::Previous);
    else if(!live&&p.r&&!prev.r)send(Key::Next);
    else if(photo&&p.up&&!prev.up)send(Key::Faster);
    else if(photo&&p.down&&!prev.down)send(Key::Slower);
    else if(photo&&p.xButton&&!prev.xButton)send(Key::Hide);
    else if(!live&&p.xButton&&!prev.xButton)send(g.page==Page::Home||g.page==Page::Replay?Key::Tour:Key::Quick);
    else if(dir&&(lastDir!=dir||now>=nextRepeat)){
        send(std::array<Key,4>{Key::Up,Key::Down,Key::Left,Key::Right}[dir-1]);
        nextRepeat=now+(lastDir!=dir?.36f:.125f);
    }
    lastDir=dir;prev=p;prevSecond=second;
    ControlState c;
    if(g.running()&&g.choice.duel()){
        // One connected pad belongs to the guest. With two pads device
        // assignment is stable for the entire match, even across pauses.
        auto read=[&](Input& out,const PadInput& pad,bool gas,bool brake,int steer,bool drift,bool thrust){
            out.gas=gas?1.f:sat(pad.rt);
            out.brake=brake?1.f:sat(pad.lt);
            out.turn=steer?float(steer):axis(pad.x);
            out.drift=drift||pad.xButton;out.boost=thrust||pad.a;
        };
        const PadInput first=g.secondController?p:PadInput{};
        const PadInput& guest=g.secondController?second:p;
        read(c.wheel,first,held[W],held[S],int(held[D])-int(held[A]),held[Space],shift);
        read(c.guest,guest,held[Up],held[Down],int(held[Right])-int(held[Left]),held[J]||held[Comma],held[K]||held[Period]);
        c.reverse=held[Q]||first.l;c.guestReverse=held[U]||held[Slash]||guest.l;
        return c;
    }
    c.wheel.gas=held[W]||held[Up]?1:sat(p.rt);
    c.wheel.brake=held[S]||held[Down]?1:sat(p.lt);
    int steer=int(held[D]||held[Right])-int(held[A]||held[Left]);
    c.wheel.turn=steer?float(steer):x;
    c.wheel.boost=shift||p.a;c.wheel.drift=held[Space]||p.xButton;c.reverse=held[Q]||p.l;
    bool arrows=g.page==Page::Photo;
    float leftRight=int(held[D]||(arrows&&held[Right]))-int(held[A]||(arrows&&held[Left]));
    float vertical=int(held[W]||(arrows&&held[Up]))-int(held[S]||(arrows&&held[Down]));
    c.viewX=clamp(leftRight+pan,-1.f,1.f);c.viewY=clamp(vertical+tilt,-1.f,1.f);
    c.zoom=clamp(float(held[Minus]||held[KeypadMinus])-float(held[Plus]||held[KeypadPlus])+p.lt-p.rt,-1.f,1.f);
    return c;
}
} // namespace tide
