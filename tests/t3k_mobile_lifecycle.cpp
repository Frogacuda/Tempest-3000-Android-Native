#include "../src/android/mobile_display.h"
#include "../src/android/mobile_ui.h"
#include "../src/t3k_native.h"
#include <cstdio>
#include <cstdlib>
#include <algorithm>
using namespace tempest_native;
static void need(bool ok,const char* why){if(!ok){std::fprintf(stderr,"mobile recovery: %s / %s\n",why,SDL_GetError());std::exit(1);}}
static std::vector<uint8_t> pixels(SDL_Renderer* renderer){
    auto* raw=SDL_RenderReadPixels(renderer,nullptr);need(raw,"screen readback");auto* rgba=SDL_ConvertSurface(raw,SDL_PIXELFORMAT_RGBA32);SDL_DestroySurface(raw);need(rgba,"RGBA conversion");
    std::vector<uint8_t> bytes(size_t(rgba->w)*rgba->h*4);for(int y=0;y<rgba->h;++y)std::copy_n(static_cast<uint8_t*>(rgba->pixels)+y*rgba->pitch,rgba->w*4,bytes.data()+size_t(y)*rgba->w*4);SDL_DestroySurface(rgba);return bytes;
}
int main(){
    need(SDL_Init(SDL_INIT_VIDEO),"SDL init");auto* window=mobile::create_window("Mobile recovery test",960,600,SDL_WINDOW_HIDDEN);
    auto* renderer=t3knative::CreateRenderer(window);need(renderer&&t3knative::InitPipeline(renderer),"game GPU pipeline");
    std::printf("Mobile recovery backend: %s\n",SDL_GetGPUDeviceDriver(SDL_GetGPURendererDevice(renderer)));
    auto* device=SDL_GetGPURendererDevice(renderer);mobile::DisplayRecovery display;mobile::Interface ui;ui.configure();ui.open=true;
    {
        t3knative::Renderer game;t3knative::Picture picture;t3knative::Op fill{};fill.kind=t3knative::Op::kFill;fill.x=0;fill.y=0;fill.w=360;fill.h=240;fill.colour={.4f,.5f,.5f,1};picture.ops.push_back(fill);
        t3knative::Seg line{30,40,320,180,{.9f,.8f,.2f,1},{.7f,.2f,.8f,1},4};picture.segs.push_back(line);t3knative::Op lines{};lines.kind=t3knative::Op::kSegs;lines.count=1;picture.ops.push_back(lines);
        SDL_FRect dst{0,0,960,600};game.Draw(renderer,picture,picture.segs,dst,1);std::string error;t3knative::FeedbackState original;
        need(game.CaptureFeedback(renderer,original,error),"original feedback");
        ui.draw(renderer,960,600);auto expected=pixels(renderer);
        auto* scratch=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_TARGET,100,100);need(scratch,"scratch target");
        for(int cycle=0;cycle<12;++cycle){
            display.focus(false);need(!display.visible()&&!display.ready(renderer,window),"focus loss suspends display");
            if(cycle%2==0){display.background();display.foreground(false);need(!display.visible(),"foreground waits for focus");}
            display.focus(true);need(display.pending()&&display.ready(renderer,window)&&!display.pending(),"surface reclaim");
            need(SDL_GetGPURendererDevice(renderer)==device,"recovery preserves GPU device");
            // Deliberately leave offscreen state active: the pause UI must
            // establish its own output target/viewport/clip/scale/shader state.
            SDL_SetRenderTarget(renderer,scratch);SDL_SetRenderScale(renderer,2,2);SDL_Rect clip{0,0,1,1};SDL_SetRenderClipRect(renderer,&clip);
            ui.draw(renderer,960,600);need(SDL_GetRenderTarget(renderer)==nullptr,"overlay targets actual window");need(pixels(renderer)==expected,"menu pixels survive game state and surface rebind");
            t3knative::FeedbackState after;need(game.CaptureFeedback(renderer,after,error)&&after.width==original.width&&after.height==original.height&&after.format==original.format&&after.pixels==original.pixels,"feedback history unchanged");
            game.Redraw(renderer,dst);need(SDL_RenderPresent(renderer),"present after recovery");
        }
        SDL_DestroyTexture(scratch);
    }
    t3knative::ShutdownPipeline();SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();
    std::puts("Mobile recovery: 12 focus/background/reclaim cycles, exact menu pixels, preserved GPU device and feedback passed");
}
