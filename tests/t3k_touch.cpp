#include "t3k_runtime/native_touch_input.h"
#include <cstdio>
#include <cstdlib>
using namespace tempest_native;
static void require(bool ok,const char* message){if(!ok){std::fprintf(stderr,"touch: %s\n",message);std::exit(1);}}
int main(){
    {
        require(NativeTouchInput::joystick_boost(.10)==0&&NativeTouchInput::joystick_boost(.25)==1,"ten-percent centre and quarter-screen full hold");
        require(std::abs(NativeTouchInput::joystick_boost(.175)-.5)<1e-12&&NativeTouchInput::joystick_boost(-.25)==-1,"smooth symmetric hold ramp");
        NativeTouchInput slide,stick;stick.direction(NativeTouchInput::Direction::joystick);
        slide.down(1,.3,.5);stick.down(1,.3,.5);
        for(double x:{.31,.35,.4,.36,.3}){
            slide.motion(1,x,.5,1);stick.motion(1,x,.5,1);
            require(slide.sample(.4).words==stick.sample(.4).words,"centre-region movement exactly matches the existing slide path");
        }
        auto still=stick.sample(.4);for(unsigned i=0;i<120;++i)require(stick.sample(.4).words[2]==still.words[2],"holding inside centre produces no drift");
        stick.motion(1,.5,.5,1);stick.sample(.4);auto previous=stick.sample(.4).words[2];
        require(stick.sample(.4).words[2]!=previous,"outer hold continues moving without motion events");
        stick.controller_axis(0,22000);require(!stick.joystick_boost_active()&&stick.sample(.4).words[0]==0,"held virtual stick cannot steal controller ownership");
        stick.motion(1,.51,.5,1);require(stick.joystick_boost_active(),"intentional touch motion regains ownership");stick.sample(.4);
        stick.up(1);auto stopped=stick.sample(.4);for(unsigned i=0;i<30;++i)require(stick.sample(.4).words[2]==stopped.words[2],"release immediately stops continuous boost");
        stick.down(2,.3,.5);stick.motion(2,.6,.5,1);stick.sample(.4);stick.clear();auto cleared=stick.sample(.4);require(stick.sample(.4).words[2]==cleared.words[2],"focus/pause cancellation stops held movement");
    }
    {NativeTouchInput sensitive;sensitive.down(1,.1,.5);sensitive.motion(1,.11,.5,1);
     require(sensitive.sample().words[2]>>8==28,"eight-times touch baseline with fractional counts");
     sensitive.motion(1,.1,.5,1);require(sensitive.sample().words[2]==0,"sensitivity preserves equal opposite movement");}
    for(auto size: {std::array<double,2>{800,600},{1280,720},{1680,720}}){
        auto layout=native_touch_buttons(size[0],size[1]);
        require(layout[0].radius==54*std::min(size[0],size[1])/600,"buttons enlarged 50 percent");
        for(const auto& b:layout)require(b.x-b.radius>=size[0]*2/3&&b.x+b.radius<=size[0]&&b.y+b.radius<=size[1]&&b.y-b.radius>=0,"enlarged buttons stay in action third");
        for(size_t a=0;a<layout.size();++a)for(size_t b=a+1;b<layout.size();++b)
            require(std::hypot(layout[a].x-layout[b].x,layout[a].y-layout[b].y)>layout[a].radius+layout[b].radius,"enlarged action circles do not overlap");
    }
    NativeTouchInput input;input.take_changed();auto buttons=native_touch_buttons(1280,720);
    auto fire=buttons[0],jump=buttons[1],zap=buttons[2];
    require(!input.down(99,.9,.2),"empty right side is not a giant button");
    require(input.down(1,.2,.5)&&input.down(2,fire.x/1280,fire.y/720)&&input.down(3,jump.x/1280,jump.y/720),"slide/fire/jump multitouch");
    input.motion(1,.3,.5,1);auto first=input.sample();
    require(first.words[0]==0x4000100F&&(first.words[1]>>16)==0x5000,"rotor and simultaneous native buttons");
    require((first.words[2]>>8)>0,"relative slide moves counter");
    input.motion(1,.8,.9,1);auto crossed=input.sample();
    require((crossed.words[1]>>16)==0x5000,"crossing zones retains rotor role");
    input.up(2);input.up(3);require(input.sample().words[1]==0,"independent button release");
    input.down(4,fire.x/1280,fire.y/720);require(input.sample().words[1]>>16==0x4000,"held touch action before handover");
    input.controller_axis(0,3000);require(input.source()==NativeTouchInput::Source::touch,"stick noise cannot steal touch");
    input.controller_axis(0,20000);require(input.source()==NativeTouchInput::Source::controller&&input.take_changed(),"meaningful axis takes control");
    require(input.sample().words[0]==0,"old touch actions released on handover");
    input.motion(1,.81,.9,1);auto resumed=input.sample();require(input.source()==NativeTouchInput::Source::touch&&resumed.words[1]==0,"still-down slide can regain control without stale fire");
    input.up(1);input.up(4);
    input.down(7,.1,.2);auto rebased=input.sample();require(rebased.words[2]==resumed.words[2],"finger reposition creates no jump");
    input.enable(false,true);require(!input.down(8,.9,.9)&&input.source()==NativeTouchInput::Source::controller,"disabled touch ignored");
    input.enable(true,false);input.controller_button(true);require(input.source()==NativeTouchInput::Source::touch,"disabled controller ignored");
    input.down(9,zap.x/1280,zap.y/720);require(input.sample().words[1]>>16==8,"zapper uses rotor button contract");
    input.clear();require(input.sample().words[1]==0,"focus/overlay cancellation releases buttons");
    require(!input.down(10,NAN,.2)&&!input.down(11,.2,2),"invalid coordinates rejected");
    input.enable(false,false);require(input.touch_enabled(),"cannot disable both inputs");
    input.mode(NativeTouchInput::Mode::gestures);
    input.down(20,.9,.3,100000000);
    for(unsigned frame=0;frame<360;++frame)require(input.sample().words[1]>>16==0x4000,"gesture hold continuously asserts native fire");
    input.up(20,4000000000);require(input.sample().words[1]==0,"release stops firing without another pulse");
    input.down(21,.9,.3,5000000000);input.up(21,5030000000);
    require(input.sample().words[1]>>16==0x4000&&input.sample().words[1]==0,"tap between polls is not lost");
    input.down(22,.9,.3,5100000000);
    require(input.sample().words[1]>>16==0x4008,"second tap zaps immediately while holding fire");
    require(input.sample().words[1]>>16==0x4000,"zapper does not repeat during hold");input.up(22,5130000000);
    require(input.sample().words[1]==0,"double-tap release stops firing");
    input.down(23,.9,.8,5400000000);input.motion(23,.9,.65,1);
    require(input.sample().words[1]>>16==0x5000,"upward swipe jumps while fire stays held");
    require(input.sample(.2).words[1]>>16==0x5000,"swipe holds jump while fire continues");input.up(23,5500000000);
    require(input.sample(.2).words[1]>>16==0x1000,"swipe release stops fire but keeps jump powered");
    input.jump_airborne(true);for(unsigned i=0;i<20;++i)require(input.sample(.2).words[1]>>16==0x1000,"airborne jump stays powered");input.jump_airborne(false);
    require(input.sample().words[1]==0,"swipe release stops firing");
    input.down(24,.8,.5,5600000000);input.motion(24,.95,.5,1);
    require(input.sample().words[1]>>16==0x4000,"right-side horizontal movement keeps firing");input.up(24,5650000000);
    require(input.sample().words[1]==0,"horizontal movement release stops firing");
    input.down(25,.9,.8,5700000000);input.motion(25,.9,.65,1);input.cancel(25);
    require(input.sample().words[1]==0,"cancellation discards unpublished fire and jump");
    input.down(26,.9,.3,5800000000);input.sample();input.mode(NativeTouchInput::Mode::buttons);
    require(input.sample().words[1]==0,"mode change clears gesture-held fire");
    input.mode(NativeTouchInput::Mode::gestures);input.down(27,.9,.7);input.down(28,.8,.7);input.sample();input.up(27);
    require(input.sample().words[1]>>16==0x4000,"releasing one of two held fingers keeps fire");input.cancel(28);
    require(input.sample().words[1]==0,"last cancelled finger releases fire");
    input.enable(true,true);input.down(29,.9,.5);input.sample();input.controller_button(true);
    require(input.sample().words[1]==0,"controller handover cancels held gesture fire");
    for(double tick:{1.0,.4,.2}){
        NativeTouchInput gesture;gesture.mode(NativeTouchInput::Mode::gestures);
        gesture.down(1,.9,.8);gesture.motion(1,.9,.65,1);gesture.up(1);
        require((gesture.sample(tick).words[1]>>16)&0x1000,"quick released swipe reaches jump");
        gesture.jump_airborne(false);require((gesture.sample(tick).words[1]>>16)&0x1000,"ground sample before takeoff does not cancel jump");
        gesture.jump_airborne(true);gesture.jump_airborne(false);require(gesture.sample(tick).words[1]==0,"landing releases jump without repeat");
        gesture.down(2,.9,.8);gesture.motion(2,.9,.65,1);gesture.sample(tick);gesture.clear();require(gesture.sample(tick).words[1]==0,"pause clears latched jump");
        gesture.down(3,.9,.8);gesture.motion(3,.9,.65,1);gesture.sample(tick);gesture.controller_button(true);require(gesture.sample(tick).words[1]==0,"controller takeover clears latched jump");
        gesture.down(4,.9,.8);gesture.motion(4,.9,.65,1);gesture.up(4);for(unsigned i=0;i<1000;++i)gesture.sample(tick);require(gesture.sample(tick).words[1]==0,"unavailable jump cannot latch indefinitely");
    }
    std::puts("Touch input: multitouch, captured roles, relative rotor, arbitration, cancellation and disabled sources passed");
}
