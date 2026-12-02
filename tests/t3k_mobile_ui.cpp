#include "../src/android/mobile_ui.h"
#include "../src/settings.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
using namespace tempest_native;
static void need(bool value,const char* why){if(!value){std::fprintf(stderr,"mobile UI: %s / %s\n",why,SDL_GetError());std::exit(1);}}
int main(int argc,char** argv){
    if(auto* source=std::getenv("T3K_TITLE_SYSTEM")){
        std::ifstream input(source,std::ios::binary);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(input)),{});
        mobile::GameTitleLogo title;need(mobile::decode_game_title(bytes,title),"original game title decode");
        size_t points=0;for(auto& path:title.paths)points+=path.size();need(title.paths.size()==11&&points==40,"complete original title geometry");
        need(title.numberPaths.size()==8&&title.numberPaths[1].front()[0]>title.numberLeft,"original numeral strokes and short middle of three");
        need(title.numberRight-title.numberLeft==47&&title.numberBottom-title.numberTop==10,"original numeral proportions and thirteen-texel advances");
        for(unsigned zero=0;zero<3;++zero){const auto& slash=title.numberPaths[3+zero*2];need(slash.size()==2&&slash.front()[0]<slash.back()[0]&&slash.front()[1]>slash.back()[1],"all three original zeros retain their diagonal slash");}
        need(!mobile::decode_game_title(std::span<const uint8_t>(bytes).first(32),title),"truncated memory rejected");
        auto corrupt=bytes;auto word=[&](uint32_t address){size_t n=address&0x7fffff;return uint32_t(bytes[n])<<24|uint32_t(bytes[n+1])<<16|uint32_t(bytes[n+2])<<8|bytes[n+3];};
        uint32_t stream=word(word(word(0x800B30E0+31*4)+24)+28);size_t at=stream&0x7fffff;
        corrupt[at]=0x80;corrupt[at+1]=0;corrupt[at+2]=0;corrupt[at+3]=3;
        need(!mobile::decode_game_title(corrupt,title),"unsupported title command rejected");
        need(mobile::load_title_logo(bytes),"install game title");
    }
    need(argc==2,"screenshot output argument");need(SDL_Init(SDL_INIT_VIDEO),"SDL init");
    auto* window=SDL_CreateWindow("Android vector interface preview",1280,720,SDL_WINDOW_HIDDEN);
    auto* renderer=SDL_CreateRenderer(window,"gpu");need(renderer,"renderer");
    SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.scancode=SDL_SCANCODE_AC_BACK;
    mobile::Action action;mobile::Interface ui;settings::Set("android_touch_direction","");ui.configure();need(ui.joystick,"fresh settings default to slide joystick");settings::Set("android_touch_direction","slide");ui.configure();need(!ui.joystick,"explicit slide preference survives configure");need(ui.event(event,1280,720,action)&&ui.open,"Back opens interface");
    ui.draw(renderer,1280,720);auto* surface=SDL_RenderReadPixels(renderer,nullptr);need(surface,"read vector preview");need(SDL_SaveBMP(surface,argv[1]),"save vector preview");SDL_DestroySurface(surface);
    auto key=[&](SDL_Scancode code){SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.scancode=code;ui.event(e,1280,720,action);};
    auto capture=[&](const char* suffix){ui.draw(renderer,1280,720);auto* image=SDL_RenderReadPixels(renderer,nullptr);need(image,"submenu readback");need(SDL_SaveBMP(image,(std::string(argv[1])+suffix).c_str()),"submenu screenshot");SDL_DestroySurface(image);};
    key(SDL_SCANCODE_DOWN);key(SDL_SCANCODE_RETURN);need(ui.open&&action==mobile::Action::none,"Game opens");
    ui.slotNote="Empty native slot";capture(".game.bmp");
    settings::Set("state_slot","5");key(SDL_SCANCODE_RIGHT);need(settings::Num("state_slot",0)==1,"five slots wrap forward");key(SDL_SCANCODE_LEFT);need(settings::Num("state_slot",0)==5,"five slots wrap backward");
    key(SDL_SCANCODE_DOWN);key(SDL_SCANCODE_LEFT);need(action==mobile::Action::none,"save requires activation");key(SDL_SCANCODE_RETURN);need(action==mobile::Action::saveState&&ui.open,"save emits action and keeps paused menu visible");
    key(SDL_SCANCODE_DOWN);key(SDL_SCANCODE_RIGHT);need(action==mobile::Action::none,"load requires activation");key(SDL_SCANCODE_RETURN);need(action==mobile::Action::loadState,"load emits action");
    key(SDL_SCANCODE_DOWN);double remember=settings::Num("t3k_keep_progress",1);key(SDL_SCANCODE_RIGHT);need(settings::Num("t3k_keep_progress",1)!=remember,"remember progression toggles");key(SDL_SCANCODE_LEFT);
    key(SDL_SCANCODE_AC_BACK);need(ui.open,"Game Back returns to main");
    key(SDL_SCANCODE_DOWN);key(SDL_SCANCODE_RETURN);need(ui.open&&action==mobile::Action::none,"Graphics opens without leaving pause");
    capture(".graphics.bmp");
    key(SDL_SCANCODE_DOWN);double sharp=settings::Num("android_sharp",1);key(SDL_SCANCODE_RIGHT);
    if(!ui.original)need(settings::Num("android_sharp",1)!=sharp,"Graphics option adjusts");
    key(SDL_SCANCODE_DOWN);key(SDL_SCANCODE_RETURN);need(action==mobile::Action::recordPerformance&&ui.recording,"start optional capture");
    key(SDL_SCANCODE_RETURN);need(action==mobile::Action::recordPerformance&&!ui.recording,"stop optional capture");
    key(SDL_SCANCODE_DOWN);key(SDL_SCANCODE_RIGHT);need(action==mobile::Action::none,"Save report requires activation, not adjustment");
    key(SDL_SCANCODE_RETURN);need(action==mobile::Action::savePerformance&&!ui.recording,"Save report action");
    key(SDL_SCANCODE_AC_BACK);need(ui.open&&action==mobile::Action::none,"Back from Graphics returns to main");
    key(SDL_SCANCODE_DOWN);key(SDL_SCANCODE_RETURN);need(ui.open&&action==mobile::Action::none,"Controls opens");
    key(SDL_SCANCODE_DOWN);key(SDL_SCANCODE_RIGHT);need(ui.joystick&&settings::Str("android_touch_direction","")=="joystick","independent slide joystick selection");key(SDL_SCANCODE_UP);
    capture(".controls.bmp");
    // Input positions use the same centred 1000x600 canvas as presentation.
    event={};event.type=SDL_EVENT_FINGER_DOWN;event.tfinger.fingerID=10;event.tfinger.x=.7f;event.tfinger.y=344.f/600;
    double gain=settings::Num("android_touch_gain",1);ui.event(event,1280,720,action);ui.cancel_pointer();event.type=SDL_EVENT_FINGER_UP;ui.event(event,1280,720,action);
    need(settings::Num("android_touch_gain",1)==gain,"cancelled submenu touch cannot change sensitivity");
    event.type=SDL_EVENT_FINGER_DOWN;ui.event(event,1280,720,action);event.type=SDL_EVENT_FINGER_UP;ui.event(event,1280,720,action);
    need(settings::Num("android_touch_gain",1)!=gain,"Controls touch changes sensitivity");
    for(int i=0;i<4;++i)key(SDL_SCANCODE_DOWN);key(SDL_SCANCODE_RETURN);need(ui.open&&action==mobile::Action::none,"Controls Back row returns to main");
    event={};event.type=SDL_EVENT_GAMEPAD_BUTTON_DOWN;event.gbutton.button=SDL_GAMEPAD_BUTTON_EAST;ui.event(event,1280,720,action);
    need(!ui.open&&action==mobile::Action::resume,"gamepad Back resumes from main");
    key(SDL_SCANCODE_AC_BACK);key(SDL_SCANCODE_UP);key(SDL_SCANCODE_RETURN);need(action==mobile::Action::quit,"main navigation wraps to Exit");key(SDL_SCANCODE_AC_BACK);
    mobile::draw_message(renderer,1280,720,"Select your disc image to import the game",.4f);
    surface=SDL_RenderReadPixels(renderer,nullptr);need(surface,"import preview");need(SDL_SaveBMP(surface,(std::string(argv[1])+".import.bmp").c_str()),"save import preview");SDL_DestroySurface(surface);
    SDL_SetRenderDrawColor(renderer,3,2,10,255);SDL_RenderClear(renderer);ui.gestures=false;ui.draw(renderer,1280,720,true);
    surface=SDL_RenderReadPixels(renderer,nullptr);need(surface,"touch labels preview");need(SDL_SaveBMP(surface,(std::string(argv[1])+".touch.bmp").c_str()),"save touch preview");SDL_DestroySurface(surface);SDL_RenderPresent(renderer);
    SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();
    std::puts("Mobile vector UI: WidgetML/font/SDL presentation, overlay Back routing and touch labels passed");
}
