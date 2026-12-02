#pragma once
#include <array>
#include <algorithm>
namespace tempest_native {
enum class NativeTouchAction {rotor,fire,jump,zapper,gesture};
struct NativeTouchButton {
    NativeTouchAction action;double x,y,radius;const char* label;unsigned mask;
    bool contains(double px,double py)const{return (px-x)*(px-x)+(py-y)*(py-y)<=radius*radius;}
};
// Shared by drawing and hit testing. Circles remain circular at every aspect.
inline std::array<NativeTouchButton,3> native_touch_buttons(double width,double height){
    double s=1.5*std::min(width,height)/600;
    return {{{NativeTouchAction::fire,width-60*s,height-60*s,36*s,"FIRE",0x4000},
             {NativeTouchAction::jump,width-144*s,height-66*s,30*s,"JUMP",0x1000},
             {NativeTouchAction::zapper,width-104*s,height-140*s,26*s,"ZAP",8}}};
}
}
