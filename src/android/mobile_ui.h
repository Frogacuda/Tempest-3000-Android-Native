#pragma once
#include "widget_sdl.h"
#include "title_logo.h"
#include "../t3k_runtime/native_touch_input.h"
namespace tempest_native::mobile {
enum class Action {none,resume,restart,quit,recordPerformance,savePerformance,saveState,loadState};
class Interface {
public:
    bool open=false;
    bool touch=true,controller=true,original=false,gestures=false,joystick=true;
    unsigned pressedButtons=0;
    bool recording=false;std::string performanceNote,gameNote,slotNote;
    bool event(const SDL_Event&,int width,int height,Action&);
    void draw(SDL_Renderer*,int width,int height,bool controls=false);
    void configure();
    void cancel_pointer(){hasPointer_=false;pressed_=-1;}
private:
    Action activate(int direction=1);
    int row(float x,float y,int width,int height)const;
    enum class Page {main,game,graphics,controls};
    int rows()const{return page_==Page::main?6:page_==Page::controls?8:5;}
    bool adjustable()const{return page_==Page::game?(selected_==0||selected_==3):page_==Page::graphics?selected_<3:page_==Page::controls&&selected_<7;}
    void enter(Page page){page_=page;selected_=0;cancel_pointer();}
    Action back();
    Page page_=Page::main;
    int selected_=0,pressed_=-1;SDL_FingerID pointer_=0;bool hasPointer_=false;
    neon::widgets::Runtime widgets_;
};
inline Interface ui;
bool load_title_logo(std::span<const uint8_t> system);
void draw_message(SDL_Renderer*,int width,int height,const std::string&,float progress=-1);
}
