#include "mobile_ui.h"
#include "mobile_display.h"
#include "../settings.h"
#include "../t3k_runtime/native_input_response.h"
#include <algorithm>
#include <cstdio>
namespace tempest_native::mobile {
namespace {
using V=neon::widgets::Value;
V text(std::string id,std::string label,double x,double y,double size,V color){
    return V::Object{{"id",id},{"kind","text"},{"x",x},{"y",y},{"size",V::Array{900,size*1.4}},{"font","neon-hud"},{"fontSize",size},{"text",label},{"color",color},{"lineWidth",1.4}};
}
const V cyan=V::Array{.2,1.,.9,1.},pink=V::Array{1.,.3,.8,1.};
GameTitleLogo gameTitle;
void logo(V::Array& children,double x,double y,double scale){
    if(gameTitle.paths.empty()){
        // Before disc import the original artwork is not available yet.
        children.push_back(text("logo-fallback","TEMPEST 3000",x,y+32*scale,35*scale,pink));return;
    }
    double numberFit=390*scale/(gameTitle.numberRight-gameTitle.numberLeft);int numberId=0;
    for(const auto& path:gameTitle.numberPaths){
        V::Array points;for(auto p:path)points.push_back(V::Array{(p[0]-gameTitle.numberLeft)*numberFit,(p[1]-gameTitle.numberTop)*numberFit});
        children.push_back(V::Object{{"id","logo-number"+std::to_string(numberId++)},{"kind","vector"},{"x",x-30*scale},{"y",y},{"points",points},{"color",V::Array{.65,.3,.85,.38}},{"lineWidth",2.4*scale}});
    }
    double fit=330*scale/(gameTitle.right-gameTitle.left);int id=0;
    for(const auto& path:gameTitle.paths){
        V::Array points;for(auto p:path)points.push_back(V::Array{(p[0]-gameTitle.left)*fit,(p[1]-gameTitle.top)*fit});
        children.push_back(V::Object{{"id","logo-stroke"+std::to_string(id++)},{"kind","vector"},{"x",x},{"y",y+32*scale},{"points",points},{"color",pink},{"lineWidth",1.6*scale}});
    }
}

}
bool load_title_logo(std::span<const uint8_t> system){GameTitleLogo decoded;if(!decode_game_title(system,decoded)){gameTitle={};return false;}gameTitle=std::move(decoded);return true;}
void Interface::configure(){joystick=settings::Str("android_touch_direction","joystick")!="slide";if(settings::Str("android_touch_gain","").empty())settings::Save("android_touch_gain",settings::Str("t3k_input_gain","1"));touch=settings::Num("android_touch",1)!=0;controller=settings::Num("android_controller",1)!=0;if(!touch&&(!controller||!SDL_HasGamepad())){touch=true;settings::Save("android_touch","1");}original=settings::Num("android_original",0)!=0;gestures=settings::Str("android_touch_style","buttons")=="gestures";}
int Interface::row(float x,float y,int width,int height)const{
    float scale=std::min(width/1000.f,height/600.f);float left=(width-1000*scale)/2,top=(height-600*scale)/2;
    float px=(x*width-left)/scale,py=(y*height-top)/scale;
    int index=int(std::floor((py-190)/44));return px>=70&&px<=930&&py>=190&&index>=0&&index<rows()?index:-1;
}
Action Interface::back(){
    cancel_pointer();
    if(page_!=Page::main){auto previous=page_;enter(Page::main);selected_=previous==Page::game?1:previous==Page::graphics?2:3;return Action::none;}
    open=false;return Action::resume;
}
Action Interface::activate(int direction){
    auto save=[](const char* key,bool value){settings::Save(key,value?"1":"0");};
    auto adjust=[&](const char* key,double fallback,double step,double low,double high){
        char number[32];std::snprintf(number,sizeof(number),"%.2f",std::clamp(settings::Num(key,fallback)+direction*step,low,high));settings::Save(key,number);
    };
    if(page_==Page::main){
        switch(selected_){
        case 0:open=false;return Action::resume;
        case 1:gameNote.clear();enter(Page::game);break;
        case 2:enter(Page::graphics);break;
        case 3:enter(Page::controls);break;
        case 4:return Action::restart;
        case 5:return Action::quit;
        }
    }else if(page_==Page::game){
        switch(selected_){
        case 0:{int slot=std::clamp(int(settings::Num("state_slot",1)),1,5);slot=(slot-1+direction+5)%5+1;settings::Save("state_slot",std::to_string(slot));gameNote.clear();break;}
        case 1:return Action::saveState;
        case 2:return Action::loadState;
        case 3:save("t3k_keep_progress",settings::Num("t3k_keep_progress",1)==0);break;
        case 4:return back();
        }
    }else if(page_==Page::graphics){
        switch(selected_){
        case 0:original=!original;save("android_original",original);return Action::restart;
        case 1:if(!original)save("android_sharp",settings::Num("android_sharp",1)==0);break;
        case 2:recording=!recording;return Action::recordPerformance;
        case 3:recording=false;return Action::savePerformance;
        case 4:return back();
        }
    }else{
        switch(selected_){
        case 0:if(!touch||(controller&&SDL_HasGamepad())){touch=!touch;save("android_touch",touch);}break;
        case 1:joystick=!joystick;settings::Save("android_touch_direction",joystick?"joystick":"slide");break;
        case 2:gestures=!gestures;settings::Save("android_touch_style",gestures?"gestures":"buttons");break;
        case 3:adjust("android_touch_gain",1,.1,.1,5);break;
        case 4:if(!controller||touch){controller=!controller;save("android_controller",controller);}break;
        case 5:adjust("t3k_input_gain",1,.1,.1,5);break;
        case 6:adjust("t3k_stick_curve",2.5,.25,1,5);break;
        case 7:return back();
        }
    }
    return Action::none;
}
bool Interface::event(const SDL_Event& e,int width,int height,Action& action){
    action=Action::none;
    bool back=e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat&&(e.key.scancode==SDL_SCANCODE_AC_BACK||e.key.scancode==SDL_SCANCODE_ESCAPE);
    back|=e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN&&(e.gbutton.button==SDL_GAMEPAD_BUTTON_BACK||e.gbutton.button==SDL_GAMEPAD_BUTTON_GUIDE);
    if(back){if(open)action=this->back();else{enter(Page::main);open=true;}return true;}
    if(!open)return false;
    if(e.type==SDL_EVENT_FINGER_DOWN&&!hasPointer_){hasPointer_=true;pointer_=e.tfinger.fingerID;pressed_=row(e.tfinger.x,e.tfinger.y,width,height);if(pressed_>=0)selected_=pressed_;}
    if(e.type==SDL_EVENT_FINGER_CANCELED&&hasPointer_&&e.tfinger.fingerID==pointer_){hasPointer_=false;pressed_=-1;}
    if(e.type==SDL_EVENT_FINGER_UP&&hasPointer_&&e.tfinger.fingerID==pointer_){hasPointer_=false;if(pressed_>=0&&pressed_==row(e.tfinger.x,e.tfinger.y,width,height))action=activate(e.tfinger.x<.5f?-1:1);pressed_=-1;}
    int direction=0;
    if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat){
        if(e.key.scancode==SDL_SCANCODE_UP)direction=-1;if(e.key.scancode==SDL_SCANCODE_DOWN)direction=1;
        if(adjustable()){if(e.key.scancode==SDL_SCANCODE_LEFT)action=activate(-1);if(e.key.scancode==SDL_SCANCODE_RIGHT)action=activate(1);}if(e.key.scancode==SDL_SCANCODE_RETURN)action=activate(1);
    }
    if(e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN){
        if(e.gbutton.button==SDL_GAMEPAD_BUTTON_DPAD_UP)direction=-1;if(e.gbutton.button==SDL_GAMEPAD_BUTTON_DPAD_DOWN)direction=1;
        if(adjustable()){if(e.gbutton.button==SDL_GAMEPAD_BUTTON_DPAD_LEFT)action=activate(-1);if(e.gbutton.button==SDL_GAMEPAD_BUTTON_DPAD_RIGHT)action=activate(1);}if(e.gbutton.button==SDL_GAMEPAD_BUTTON_SOUTH)action=activate(1);
        if(e.gbutton.button==SDL_GAMEPAD_BUTTON_EAST){action=this->back();}
    }
    selected_=(selected_+direction+rows())%rows();return true;
}
void Interface::draw(SDL_Renderer* renderer,int width,int height,bool controls){
    if(!controls)prepare_screen(renderer);
    V::Array children;
    if(controls){
        if(gestures)return;
        double scale=std::min(width/1000.,height/600.);double cw=width/scale,ch=height/scale;
        for(const auto& button:native_touch_buttons(cw,ch)){
            bool pressed=(pressedButtons&button.mask)!=0;
            V tint=pressed?V::Array{1.,.5,.9,.95}:V::Array{.85,.5,.85,.4};
            V::Array points;for(int n=0;n<40;++n){double angle=n*6.283185307179586/40;points.push_back(V::Array{button.radius*std::cos(angle),button.radius*std::sin(angle)});}
            std::string id=button.label;
            children.push_back(V::Object{{"id","ring"+id},{"kind","vector"},{"x",button.x},{"y",button.y},{"lineWidth",pressed?2.:1.1},{"color",tint},{"closed",true},{"points",points}});
            double font=button.action==NativeTouchAction::fire?21:16.5;
            auto label=text("label"+id,button.label,button.x-button.radius,button.y-font*.5,font,tint);
            label["size"]=V::Array{button.radius*2,font*1.4};label["align"]="center";children.push_back(label);
        }
        widgets_.document(V::Object{{"widgetVersion",1},{"canvas",V::Array{cw,ch}},{"root",V::Object{{"id","controls"},{"kind","group"},{"children",children}}}});
    }else{
        children.push_back(V::Object{{"id","background"},{"kind","rect"},{"size",V::Array{1000,600}},{"color",V::Array{.015,.01,.04,.98}}});
        logo(children,70,25,1.);
        children.push_back(text("section",page_==Page::main?"PAUSED":page_==Page::game?"GAME":page_==Page::graphics?"GRAPHICS":"CONTROLS",70,148,18,cyan));
        char gain[80],touchGain[80],curve[80];
        std::snprintf(touchGain,sizeof(touchGain),"Touch sensitivity  %.1f",settings::Num("android_touch_gain",1));
        std::snprintf(gain,sizeof(gain),"Stick sensitivity  %.1f",settings::Num("t3k_input_gain",1));
        std::snprintf(curve,sizeof(curve),"Stick curve  %.2f",settings::Num("t3k_stick_curve",2.5));
        std::vector<std::string> labels;
        if(page_==Page::main)labels={"Resume","Game  >","Graphics  >","Controls  >","Restart game","Exit"};
        else if(page_==Page::game)labels={"Save slot  "+settings::Str("state_slot","1"),"Save state","Load state",settings::Num("t3k_keep_progress",1)!=0?"Remember furthest level  On":"Remember furthest level  Off","Back"};
        else if(page_==Page::graphics)labels={original?"Experience  Original":"Experience  Enhanced / Auto",original?"Sharp beams  Original":settings::Num("android_sharp",1)!=0?"Sharp beams  On":"Sharp beams  Off",recording?"Stop performance capture":"Start performance capture","Save performance report","Back"};
        else labels={touch?"Touch  On":"Touch  Off",joystick?"Touch movement  Slide joystick":"Touch movement  Slide",gestures?"Touch actions  Gestures":"Touch actions  Buttons",touchGain,controller?"Controller  On":"Controller  Off",gain,curve,"Back"};
        for(int i=0;i<rows();++i)children.push_back(text("row"+std::to_string(i),(i==selected_?"> ":"  ")+labels[i],70,190+i*44,23,i==selected_?pink:cyan));
        if(page_==Page::game)children.push_back(text("state-status",(gameNote.empty()?slotNote:gameNote).substr(0,90),70,495,13,cyan));
        if(page_==Page::graphics&&!performanceNote.empty())children.push_back(text("performance-status",performanceNote.substr(0,64),70,495,13,cyan));
        children.push_back(text("help",page_==Page::controls&&gestures?"HOLD FIRE / SWIPE UP JUMP / DOUBLE TAP ZAP":page_==Page::main?"BACK TO RESUME / SELECT TO OPEN":"BACK TO MENU / LEFT-RIGHT TO ADJUST",70,550,14,cyan));
        children.push_back(text("upstream-credit","TEMPEST COLLECTION FORK",70,575,11,V::Array{.2,1.,.9,.5}));
        children.push_back(text("build","VERSION 1.0",820,575,11,V::Array{.2,1.,.9,.5}));
        widgets_.document(V::Object{{"widgetVersion",1},{"canvas",V::Array{1000,600}},{"root",V::Object{{"id","menu"},{"kind","group"},{"children",children}}}});
        SDL_SetRenderDrawColor(renderer,3,2,10,255);SDL_RenderClear(renderer);
    }
    draw_widgets(renderer,widgets_.update(0,{width,height}));
}
void draw_message(SDL_Renderer* renderer,int width,int height,const std::string& message,float progress){
    prepare_screen(renderer);
    neon::widgets::Runtime widgets;V::Array children;
    logo(children,70,65,1.);
    std::string remaining=message;int line=0;
    while(!remaining.empty()&&line<5){size_t length=remaining.size()<=52?remaining.size():remaining.rfind(' ',52);if(length==std::string::npos||length==0)length=std::min(size_t(52),remaining.size());
        children.push_back(text("message"+std::to_string(line),remaining.substr(0,length),70,210+line*32,22,cyan));remaining.erase(0,length);while(!remaining.empty()&&remaining.front()==' ')remaining.erase(0,1);++line;}

    if(progress>=0)children.push_back(V::Object{{"id","progress"},{"kind","rect"},{"x",70},{"y",410},{"size",V::Array{860,5}},{"fill",double(progress)},{"color",cyan}});
    widgets.document(V::Object{{"widgetVersion",1},{"canvas",V::Array{1000,600}},{"root",V::Object{{"id","status"},{"kind","group"},{"children",children}}}});
    SDL_SetRenderDrawColor(renderer,3,2,10,255);SDL_RenderClear(renderer);draw_widgets(renderer,widgets.update(0,{width,height}));
}
}

