#include <SDL3/SDL_main.h>
#include <SDL3/SDL.h>
#include <jni.h>
#include "mobile_ui.h"
#include "mobile_display.h"
#include "asset_import.h"
#include "../t3k_runtime/native_collection_config.h"
#include "../t3k_runtime/native_frame_platform.h"
#include "../t3k_runtime/native_timing_profile.h"
#include "../t3k_scores.h"
#include <atomic>
#include <mutex>
#include <thread>
int run(const char*,const std::string&);
namespace tempest_native::mobile {
namespace {
struct Selection {std::mutex mutex;bool complete=false;std::string path;};
void SDLCALL selected(void* opaque,const char* const* files,int){auto& state=*static_cast<Selection*>(opaque);std::lock_guard lock(state.mutex);state.path=files&&files[0]?files[0]:"";state.complete=true;}
unsigned display_rate(){
    auto* env=static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());auto activity=static_cast<jobject>(SDL_GetAndroidActivity());
    auto type=env->GetObjectClass(activity);auto method=env->GetMethodID(type,"requestGameRefresh","()I");
    unsigned hz=method?unsigned(env->CallIntMethod(activity,method)):60;
    if(env->ExceptionCheck()){env->ExceptionClear();hz=60;}
    env->DeleteLocalRef(type);env->DeleteLocalRef(activity);return hz>=120?120:60;
}
struct ImportActivity {
    JNIEnv* env=static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    jobject activity=static_cast<jobject>(SDL_GetAndroidActivity());
    jclass type=env->GetObjectClass(activity);
    ~ImportActivity(){env->DeleteLocalRef(type);env->DeleteLocalRef(activity);}
    void call(const char* name){env->CallVoidMethod(activity,env->GetMethodID(type,name,"()V"));}
    std::string poll(){auto value=static_cast<jstring>(env->CallObjectMethod(activity,env->GetMethodID(type,"pollImport","()Ljava/lang/String;")));if(!value)return {};const char* text=env->GetStringUTFChars(value,nullptr);std::string out=text;env->ReleaseStringUTFChars(value,text);env->DeleteLocalRef(value);return out;}
    int64_t bytes(const char* name){return env->CallLongMethod(activity,env->GetMethodID(type,name,"()J"));}
    void cleanup(bool success){env->CallVoidMethod(activity,env->GetMethodID(type,"finishDownload","(Z)V"),jboolean(success));}
};
bool ensure_assets(const std::string& destination){
    {NativeDiscImage existing(destination);std::vector<uint8_t> program;if(existing.read_file("NUON.RUN",program))return true;}
    auto* window=create_window("Tempest 3000 import",1280,720,SDL_WINDOW_FULLSCREEN|SDL_WINDOW_HIGH_PIXEL_DENSITY);
    auto* renderer=window?t3knative::CreateRenderer(window):nullptr;if(!renderer){if(window)SDL_DestroyWindow(window);return false;}
    bool quit=false,picking=false,working=false,choosing=false,downloaded=false;ImportActivity importer;DisplayRecovery display;static Selection selection;
    std::atomic<bool> cancel=false,finished=false;std::atomic<float> progress=0;
    bool success=false;std::string error,message="VERSION 1.0 - TAP TO IMPORT A DISC IMAGE OR DOWNLOAD FROM YOUR URL";std::thread worker;
    while(!quit){
        SDL_Event event;while(SDL_PollEvent(&event)){
            pads::HandleEvent(event);
            if(event.type==SDL_EVENT_QUIT)quit=true;
            if(event.type==SDL_EVENT_WILL_ENTER_BACKGROUND)display.background();
            if(event.type==SDL_EVENT_DID_ENTER_FOREGROUND)display.foreground((SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS)!=0);
            if(event.type==SDL_EVENT_WINDOW_FOCUS_LOST&&event.window.windowID==SDL_GetWindowID(window))display.focus(false);
            if(event.type==SDL_EVENT_WINDOW_FOCUS_GAINED&&event.window.windowID==SDL_GetWindowID(window))display.focus(true);
            if(event.type==SDL_EVENT_KEY_DOWN&&event.key.scancode==SDL_SCANCODE_AC_BACK&&!picking){if(choosing){importer.call("cancelDownload");message="CANCELLING DOWNLOAD";}else quit=true;}
            bool begin=event.type==SDL_EVENT_FINGER_UP||(event.type==SDL_EVENT_KEY_DOWN&&event.key.scancode==SDL_SCANCODE_RETURN)||event.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN;
            if(begin&&!working&&!picking&&!choosing){
                importer.call("requestImport");choosing=true;message="CHOOSE AN IMPORT SOURCE";
            }
            
        }
        std::string source;
        if(choosing){
            auto result=importer.poll();
            if(result=="@local"){
                choosing=false;{std::lock_guard lock(selection.mutex);selection.complete=false;selection.path.clear();}
                SDL_ShowOpenFileDialog(selected,&selection,window,nullptr,0,nullptr,false);picking=true;message="CHOOSE YOUR DISC IMAGE";
            }else if(result=="@cancel"){choosing=false;message="IMPORT CANCELLED - TAP TO TRY AGAIN";progress=0;}
            else if(result.starts_with("@error:")){choosing=false;message=result.substr(7)+" - TAP TO RETRY";progress=0;}
            else if(result=="@downloading"){
                auto bytes=importer.bytes("downloadedBytes"),total=importer.bytes("downloadSize");
                message="DOWNLOADING "+std::to_string(bytes/(1024*1024))+" MB";
                if(total>0)message+=" OF "+std::to_string(total/(1024*1024))+" MB";
                message+=" - BACK TO CANCEL";progress=total>0?float(double(bytes)/total):-1;
            }else if(!result.empty()){source=result;downloaded=true;choosing=false;progress=0;}
        }
        if(picking){std::lock_guard lock(selection.mutex);if(selection.complete){source=selection.path;picking=false;if(source.empty())message="IMPORT CANCELLED - TAP TO TRY AGAIN";}}
        if(!source.empty()){
            working=true;message="IMPORTING GAME DATA AND VORBIS MUSIC";
            worker=std::thread([&,source]{
                SDL_IOStream* io=SDL_IOFromFile(source.c_str(),"rb");
                if(!io){error="Cannot open selected file";finished=true;return;}
                int fd=int(SDL_GetNumberProperty(SDL_GetIOProperties(io),SDL_PROP_IOSTREAM_FILE_DESCRIPTOR_NUMBER,-1));
                if(fd<0)error="Selected provider does not expose a seekable file";
                else success=import_assets_descriptor(fd,destination,error,[&](float value){progress=value;return !cancel.load();});
                SDL_CloseIO(io);finished=true;
            });
        }
        if(working&&finished){worker.join();working=false;if(downloaded){importer.cleanup(success);downloaded=false;}if(success)break;message=error+" - TAP TO RETRY";finished=false;progress=0;}
        if(display.ready(renderer,window)){int w=0,h=0;SDL_GetRenderOutputSize(renderer,&w,&h);draw_message(renderer,w,h,message,(working||choosing)?progress.load():-1);SDL_RenderPresent(renderer);}
        SDL_Delay(display.visible()?16:30);
    }
    cancel=true;importer.call("cancelDownload");if(worker.joinable())worker.join();if(downloaded)importer.cleanup(success);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);return success&&!quit;
}
}
}
int main(int,char**){
    using namespace tempest_native;
    SDL_SetHint(SDL_HINT_ANDROID_BLOCK_ON_PAUSE,"0");
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON,"1");
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS,"0");SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS,"0");
    if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_GAMEPAD))return 1;
    char* preferences=SDL_GetPrefPath("TempestCollection","Tempest3000");if(!preferences){SDL_Quit();return 1;}
    collection.userdata=preferences;SDL_free(preferences);collection.logicHz=collection.sceneHz=120;load_collection_settings();
    std::string pack=(collection.userdata/"assets.t3kpack").string();
    if(!mobile::ensure_assets(pack)){SDL_Quit();return 0;}
    unsigned refresh=mobile::display_rate();
    t3kscores::Init((collection.userdata/"t3k_highscores.txt").string(),true);
    int result=1;bool restart;
    do{
        restart=false;mobile::ui.configure();mobile::ui.open=false;
        settings::Set("native_update_hz",std::to_string(refresh));
        settings::Set("native_high_framerate",mobile::ui.original?"0":refresh>=120?"1":"60");
        settings::Set("native_view","1");settings::Set("resolution","0");settings::Set("crt","0");
        settings::Set("sharp_vectors",!mobile::ui.original&&settings::Num("android_sharp",1)!=0?"1":"0");
        settings::Set("native_precise_web",mobile::ui.original?"0":"1");
        for(auto& field:timingFields)settings::Set(field.key,std::to_string(field.initial));
        try{result=run(pack.c_str(),"");}
        catch(const NativeRestart&){t3kscores::Restart();restart=true;}
        catch(const std::exception& e){SDL_Log("Native Tempest 3000: %s",e.what());result=1;}
    }while(restart);
    SDL_Quit();return result;
}
