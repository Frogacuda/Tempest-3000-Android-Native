#pragma once
#include "../t3k_runtime/native_live_profile.h"
#include "../settings.h"
#include <memory>
#include <mutex>
namespace tempest_native::mobile {
class PerformanceReport {
public:
    profiling::LiveCapture capture;
    struct Export {std::string csv,status;std::mutex mutex;bool complete=false;};
    std::string status="";
    void start(SDL_Window* window,SDL_Renderer* renderer){
        poll();if(pending_){status="FINISH SAVING BEFORE A NEW CAPTURE";return;}
        int w=0,h=0;SDL_GetWindowSizeInPixels(window,&w,&h);std::ostringstream meta;
        meta<<"# Build: Android 1.0\n# Platform: "<<SDL_GetPlatform()<<"\n# Backend: "<<SDL_GetGPUDeviceDriver(SDL_GetGPURendererDevice(renderer))<<"\n# Output: "<<w<<'x'<<h<<'\n';
        for(auto key:{"native_update_hz","native_high_framerate","android_original","android_sharp","native_gameplay_speed","native_travel_speed","native_clear_speed","native_death_speed","native_entry_speed"})meta<<"# "<<key<<": "<<settings::Str(key,"default")<<'\n';
        capture.start(meta.str());status="RECORDING / REPRODUCE THE SLOWDOWN";
    }
    void stop(){capture.stop();status=capture.size()?"CAPTURE READY / SAVE PERFORMANCE REPORT":"NO RECORDED PLAY YET";}
    // Callback owns an immutable snapshot, never a pointer into the game host.
    static void SDLCALL selected(void* opaque,const char* const* files,int){
        std::unique_ptr<std::shared_ptr<Export>> owner(static_cast<std::shared_ptr<Export>*>(opaque));auto state=*owner;
        std::string result;
        if(!files)result="SAVE FAILED / "+std::string(SDL_GetError());
        else if(!files[0])result="SAVE CANCELLED / CAPTURE KEPT";
        else{
            auto* io=SDL_IOFromFile(files[0],"wb");
            if(!io)result="SAVE FAILED / "+std::string(SDL_GetError());
            else{bool ok=SDL_WriteIO(io,state->csv.data(),state->csv.size())==state->csv.size();ok=SDL_CloseIO(io)&&ok;result=ok?"PERFORMANCE REPORT SAVED":"SAVE FAILED / CAPTURE KEPT";}
        }
        std::lock_guard lock(state->mutex);state->status=std::move(result);state->complete=true;
    }
    void save(SDL_Window* window){
        stop();if(!capture.size())return;
        if(pending_){status="SAVE ALREADY OPEN";return;}
        pending_=std::make_shared<Export>();pending_->csv=capture.report();status="CHOOSE WHERE TO SAVE THE REPORT";
        // No restrictive MIME filter: Android file providers handle .csv names.
        SDL_ShowSaveFileDialog(selected,new std::shared_ptr<Export>(pending_),window,nullptr,0,"Tempest-performance.csv");
    }
    void poll(){if(pending_){bool complete;{std::lock_guard lock(pending_->mutex);complete=pending_->complete;if(complete)status=pending_->status;}if(complete)pending_.reset();}}
private:
    std::shared_ptr<Export> pending_;
};
inline PerformanceReport performance;
}
