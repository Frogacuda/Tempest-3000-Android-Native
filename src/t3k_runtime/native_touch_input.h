#pragma once
#include "native_mouse_input.h"
#include "native_touch_layout.h"
#include <map>
#include <cmath>
namespace tempest_native {
// Normalized viewport coordinates: a finger keeps its assigned role until up.
// Motion is relative, so lifting/repositioning never teleports the claw.
class NativeTouchInput {
public:
    enum class Source {touch,controller};
    enum class Mode {buttons,gestures};
    enum class Direction {slide,joystick};
    using Role=NativeTouchAction;
    struct Finger {Role role;double x;bool armed=true;double startX=0,startY=0;uint64_t begin=0;bool swiped=false;double travel=0;bool fireSampled=false,doubleTap=false;uint16_t pending=0;};
    void mode(Mode value){if(value!=mode_){clear();mode_=value;changed_=true;}}
    void direction(Direction value){if(value!=direction_){clear();direction_=value;changed_=true;}}
    static double joystick_boost(double distance){
        if(!std::isfinite(distance))return 0;
        if(std::abs(distance)>=.25-1e-9)return std::copysign(1.0,distance);
        double t=(std::clamp)((std::abs(distance)-.10)/.15,0.0,1.0);
        return std::copysign(t*t*(3-2*t),distance);
    }
    bool joystick_boost_active()const{
        if(direction_!=Direction::joystick||!touch_||source_!=Source::touch)return false;
        for(const auto& [id,finger]:fingers_)if(finger.armed&&finger.role==Role::rotor&&std::abs(finger.x-finger.startX)>.10+1e-9)return true;
        return false;
    }
    void enable(bool touch,bool controller){
        // The UI must leave at least one available source enabled.
        if(!touch&&!controller)return;
        if(touch_!=touch||controller_!=controller){clear();touch_=touch;controller_=controller;
            if(!touch_)select(Source::controller);if(!controller_)select(Source::touch);}
    }
    Source source()const{return source_;}
    bool take_changed(){bool value=changed_;changed_=false;return value;}
    bool touch_enabled()const{return touch_;}
    bool controller_enabled()const{return controller_;}
    void viewport(int width,int height){if(width>0&&height>0){width_=width;height_=height;}}
    bool down(int64_t id,double x,double y,uint64_t now=0){
        if(!touch_||!valid(x,y)||fingers_.contains(id))return false;
        Role role=Role::rotor;
        if(x>=2.0/3){if(mode_==Mode::gestures)role=Role::gesture;
            else{bool hit=false;for(const auto& button:native_touch_buttons(width_,height_))if(button.contains(x*width_,y*height_)){role=button.action;hit=true;break;}if(!hit)return false;}}
        select(Source::touch);
        if(role==Role::rotor)for(const auto& [key,finger]:fingers_)if(finger.role==Role::rotor)return false;
        auto [it,inserted]=fingers_.emplace(id,Finger{role,x,true,x,y,now});
        if(role==Role::gesture){
            bool twice=haveTap_&&now>=lastTap_&&now-lastTap_<=300000000&&
                std::hypot((x-tapX_)*width_,(y-tapY_)*height_)<=height_*.08;
            it->second.doubleTap=twice;if(twice)it->second.pending|=8;haveTap_=false;
        }
        return inserted;
    }
    void motion(int64_t id,double x,double y,double gain){
        auto it=fingers_.find(id);if(!touch_||it==fingers_.end()||!valid(x,y)||!std::isfinite(gain))return;
        if(it->second.role==Role::rotor){
            double dx=x-it->second.x;it->second.x=x;
            // Touch needs a stronger baseline than desktop relative-mouse
            // counts: one viewport width supplies 2880 rotor counts.
            if(std::abs(dx)>1e-7){select(Source::touch);it->second.armed=true;double counts=dx*2880*(std::clamp)(gain,.05,10.0);
                if(direction_==Direction::joystick)relativePending_=(std::clamp)(relativePending_+counts,-1000000.0,1000000.0);
                else spinner_.add_motion(counts);}
        }
        if(it->second.role==Role::gesture){auto& finger=it->second;double dx=(x-finger.startX)*width_,dy=(y-finger.startY)*height_;
            finger.travel=std::max(finger.travel,std::hypot(dx,dy));
            if(!finger.swiped&&-dy>=height_*.06&&-dy>std::abs(dx)*1.2){select(Source::touch);finger.armed=true;finger.swiped=true;finger.pending|=0x1000;haveTap_=false;}
        }
    }
    void up(int64_t id,uint64_t now=0){
        auto it=fingers_.find(id);if(it==fingers_.end())return;const auto finger=it->second;
        if(finger.role==Role::gesture&&finger.armed){
            // A complete tap between two polls still reaches the game once.
            // A sampled hold stops immediately on release, without another shot.
            if(!finger.fireSampled)pulses_|=0x4000;pulses_|=finger.pending;
            if(!finger.swiped&&!finger.doubleTap&&now>=finger.begin&&now-finger.begin<=250000000&&finger.travel<=height_*.035){
                haveTap_=true;lastTap_=now;tapX_=finger.startX;tapY_=finger.startY;
            }
        }
        fingers_.erase(it);
    }
    void cancel(int64_t id){fingers_.erase(id);}
    void controller_button(bool down){if(controller_&&down)select(Source::controller);}
    void controller_axis(int axis,int value){
        if(axis<0||axis>=6)return;int previous=axes_[axis];axes_[axis]=value;
        if(controller_&&std::abs(value)>8192&&std::abs(value-previous)>1024)select(Source::controller);
    }
    void jump_airborne(bool airborne){
        if(!gestureJump_)return;
        if(airborne)jumpSeenAir_=true;
        else if(jumpSeenAir_)gestureJump_=jumpSeenAir_=false;
    }
    NativeControllerPort sample(double authoredTicks=0,unsigned multiplier=1){
        if(!touch_||source_!=Source::touch)return {};
        const bool boosted=joystick_boost_active();multiplier=(std::clamp)(multiplier,1u,15u);
        if(boosted!=unitRotary_){
            auto saved=spinner_.checkpoint();saved.pending+=saved.fraction*(boosted?double(multiplier):1.0/multiplier);saved.fraction=0;
            spinner_.restore(saved);unitRotary_=boosted;
        }
        // Outside the centre, publish steering-unit rotor counts and use a
        // unit guest multiplier. This retains calibrated relative movement
        // without coarse multiplier-dependent quantization of held velocity.
        spinner_.add_motion(relativePending_*(boosted?multiplier:1));relativePending_=0;
        NativeMouseSample input{true};
        for(auto& [id,finger]:fingers_)if(finger.armed){
            if(finger.role==Role::rotor&&direction_==Direction::joystick&&std::isfinite(authoredTicks)&&authoredTicks>0&&authoredTicks<=1){
                double boost=joystick_boost(finger.x-finger.startX);
                double counts=boost*90*authoredTicks;
                // The guest counter discards its low bit. At full deflection
                // provide enough even counts to reach the native rate cap at
                // every sampling frequency, including calibrated multipliers.
                if(std::abs(boost)>=1)counts=std::copysign(std::ceil(std::abs(counts)/2)*2+2,boost);
                spinner_.add_motion(counts);
            }
            input.left|=finger.role==Role::fire||finger.role==Role::gesture;
            input.right|=finger.role==Role::jump;input.middle|=finger.role==Role::zapper;
            if(finger.role==Role::gesture)finger.fireSampled=true;
            pulses_|=finger.pending;finger.pending=0;
        }
        if(pulses_&0x1000){gestureJump_=true;jumpSeenAir_=false;jumpTicks_=0;}
        if(gestureJump_){input.right=true;jumpTicks_+=std::isfinite(authoredTicks)&&authoredTicks>0?authoredTicks:1;
            if(jumpTicks_>=96)gestureJump_=jumpSeenAir_=false;}
        auto record=spinner_.sample(input,boosted?96:80);record.words[1]|=uint32_t(pulses_)<<16;pulses_=0;return record;
    }
    void clear(){gestureJump_=jumpSeenAir_=false;jumpTicks_=0;fingers_.clear();spinner_.clear_motion();relativePending_=0;unitRotary_=false;axes_.fill(0);pulses_=0;haveTap_=false;}
private:
    static bool valid(double x,double y){return std::isfinite(x)&&std::isfinite(y)&&x>=0&&x<=1&&y>=0&&y<=1;}
    void select(Source source){if(source_==source)return;source_=source;changed_=true;gestureJump_=jumpSeenAir_=false;jumpTicks_=0;
        // Keep relative anchors so a still-down sliding finger can take over
        // again. Previous held actions remain disarmed until a new press.
        for(auto& [id,finger]:fingers_){finger.armed=false;finger.pending=0;}spinner_.clear_motion();relativePending_=0;unitRotary_=false;pulses_=0;haveTap_=false;}
    std::map<int64_t,Finger> fingers_;NativeMouseSpinner spinner_;std::array<int,6> axes_{};
    Source source_=Source::touch;bool changed_=true,touch_=true,controller_=true;
    int width_=1280,height_=720;
    Mode mode_=Mode::buttons;uint16_t pulses_=0;bool haveTap_=false;uint64_t lastTap_=0;double tapX_=0,tapY_=0;
    Direction direction_=Direction::slide;
    bool gestureJump_=false,jumpSeenAir_=false;double jumpTicks_=0;
    double relativePending_=0;bool unitRotary_=false;
};
}
