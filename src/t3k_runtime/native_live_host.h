#pragma once
#include <cinttypes>
#include <map>
#include "native_menu_flow.h"
#include "native_media.h"
#include "native_sdl_input.h"
#ifdef SDL_PLATFORM_ANDROID
#include "native_touch_input.h"
#include "../android/mobile_ui.h"
#include "../android/mobile_display.h"
#endif
#include "../android/performance_report.h"
#include "native_collection_config.h"
#include "native_service_journal.h"
#include "native_timing_trace.h"
#include "native_scene_clock.h"
#include "native_presentation_schedule.h"
#include "native_timing_profile.h"
#include "native_hud_layout.h"
#include "native_aspect.h"
#include <functional>
#include <numeric>
#include <cmath>
#include "../menu.h"
#include "../settings.h"
#include "../t3k_scores.h"
#include "../crt.h"
#include "../pixfont.h"
#include <filesystem>
namespace tempest_native {
class NativeLiveHost final:public NativeMenuHost {
public:
    NativeLiveHost(NativeMedia& media,NativeAudioStreamQueue& stream,NativeAudioBackend& audio,SDL_Window* window,SDL_Renderer* renderer,bool check,bool timed=false,NativeFrameMemory* inputMemory=nullptr):
        media_(media),stream_(stream),audio_(audio),window_(window),renderer_(renderer),check_(check),timed_(timed),inputMemory_(inputMemory){
        SDL_AudioSpec spec{SDL_AUDIO_S16,2,32000};device_=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);
        if(device_&&!SDL_ResumeAudioStreamDevice(device_))failed_=true;
        crt::SetModeDefault(0,1);crt::Init(renderer_);
        epoch_=due_=SDL_GetTicksNS();fineWindowStart_=epoch_;
        if(const char* path=std::getenv("T3K_PROFILE_CSV")){profile_=std::fopen(path,"w");if(!profile_)throw std::runtime_error("Cannot open native profile output");profiling::header(profile_);}

        if(std::getenv("T3K_LIVE_PROFILE_CSV"))mobile::performance.start(window_,renderer_);
        if(const char* path=std::getenv("T3K_BENCH_CSV")){bench_=std::fopen(path,"w");if(bench_)std::fprintf(bench_,"frame,divisions,substep,frame_ms,work_ms\n");}
    }
    ~NativeLiveHost(){
        mobile::performance.stop();
        if(const char* path=std::getenv("T3K_LIVE_PROFILE_CSV")){auto report=mobile::performance.capture.report();if(auto* file=std::fopen(path,"wb")){std::fwrite(report.data(),1,report.size(),file);std::fclose(file);}}
#ifdef SDL_PLATFORM_ANDROID
        mobile::ui.recording=false;
#endif
        if(profile_)std::fclose(profile_);if(bench_)std::fclose(bench_);if(scene_)SDL_DestroyTexture(scene_);crt::Shutdown();if(device_)SDL_DestroyAudioStream(device_);}
    struct Checkpoint{
        uint64_t frames=0,elapsed=0;
        NativeControllerPort record{};NativeMouseSpinner::Checkpoint mouse{};
        std::vector<NiseStreamRead> pending;
        int32_t mouseDelta=0;
        bool sampled=false,mouseMode=false,reseed=false,naming=false;
        double rate=24,speedFrom=24,speedTo=24;uint64_t reservedPresentationElapsed=0,reservedPresentationDuration=0; // legacy archive slots
        NativeSceneClock clock;uint64_t authoredFrames=0,sceneFineFrames=0,fineFrames=0,gameplayUpdates=0;
        SimulationStep step{};SceneCadence stepScene{},pendingScene{};uint64_t fineActiveNs=0;bool virtualTouchRotary=false;
    };
    NativeServiceJournal journal;
    std::function<void()> resumeContinuation;
    std::function<void(int)> stateAction;std::function<std::string()> stateSlotInfo;
    bool checkpoint(Checkpoint& out)const{
        if(active_)return false;
        out={frames_,(pauseStart_?pauseStart_:SDL_GetTicksNS())-epoch_,record_,mouse_.checkpoint(),pending_,mouseDelta_,sampled_,mouseMode_,reseed_,naming_,rate_,speedFrom_,speedTo_,0,0,virtualClock_,authoredFrames_,sceneFineFrames_,fineFrames_,gameplayUpdates_,step_,stepScene_,pendingScene_,fineActiveNs_+(((step_.divisions>1||timing_profile())&&!stepScene_.referenceHz)?(pauseStart_?pauseStart_:SDL_GetTicksNS())-fineWindowStart_:0),virtualTouchRotary_};return true;
    }
    bool restore(const Checkpoint& in){
        if(active_||!(in.rate>0)||in.rate>1000||!std::isfinite(in.speedFrom)||!std::isfinite(in.speedTo)||!mouse_.restore(in.mouse))return false;
        virtualTouchRotary_=in.virtualTouchRotary;frames_=in.frames;record_=in.record;pending_=in.pending;mouseDelta_=in.mouseDelta;sampled_=in.sampled;mouseMode_=in.mouseMode;reseed_=in.reseed;naming_=in.naming;
        rateFrom_=rateFrames_=displayFrames_=0;pauseStart_=0;rate_=in.rate;speedFrom_=in.speedFrom;speedTo_=in.speedTo;epoch_=SDL_GetTicksNS()-in.elapsed;
        virtualClock_=in.clock;authoredFrames_=in.authoredFrames;sceneFineFrames_=in.sceneFineFrames;fineFrames_=in.fineFrames;gameplayUpdates_=in.gameplayUpdates;
        step_=in.step;stepScene_=in.stepScene;pendingScene_=in.pendingScene;
        due_=speedTime_=SDL_GetTicksNS();presentationSchedule_.reset(due_);fineWindowStart_=due_;fineActiveNs_=in.fineActiveNs;failed_=quit_=false;
        return true;
    }
    void resume_live(){
#ifdef SDL_PLATFORM_ANDROID
        mobile::ui.open=false;touch_.clear();mobile::ui.cancel_pointer();
#endif
        SDL_ResumeAudioStreamDevice(device_);sampled_=false;suppress_=true;mouse_.clear_motion();SDL_ClearAudioStream(device_);}
    bool ready()const{return device_!=nullptr&&!failed_;}
    bool failed()const{return failed_;}
    bool quit()const{return quit_;}
    bool check()const{return check_;}
    uint64_t frames()const{return frames_;}
    bool gpu_effects()const override{return collection.logicHz==120;}
    bool precise_web_geometry()const override{return collection.logicHz==120&&settings::Num("native_precise_web",1)!=0;}
    SceneCadence scene_policy(SceneTimingKind kind)const override{
        if(!collection.sceneHz)return {};
        return activeTiming.cadence(kind);
    }
    bool timing_profile()const{return collection.logicHz==120&&collection.sceneHz!=0;}
    unsigned presentation_rate()const{return collection.presentHz?collection.presentHz:timing_profile()?activeTiming.presentationHz:0;}
    unsigned gameplay_rate()const{return activeTiming.highFramerate?activeTiming.updateHz:activeTiming.rates[0];}
    void scene_clock(SceneCadence cadence)override{pendingScene_=cadence;}
    void simulation_step(SimulationStep step)override{
        bool wasFine=(step_.divisions>1||timing_profile())&&!stepScene_.referenceHz,newFine=(step.divisions>1||timing_profile())&&!pendingScene_.referenceHz;
        auto now=SDL_GetTicksNS();
        if(wasFine&&!newFine)fineActiveNs_+=now-fineWindowStart_;
        if(!wasFine&&newFine)fineWindowStart_=now;
        if(step.divisions!=step_.divisions||pendingScene_.kind!=stepScene_.kind||pendingScene_.referenceHz!=stepScene_.referenceHz){
            due_=now;rate_=pendingScene_.referenceHz?pendingScene_.sample_hz():timing_profile()?gameplay_rate():step.divisions>1?120:24;speedTime_=0;presentationSchedule_.reset(now);
        }
        step_=step;stepScene_=pendingScene_;
    }
    uint64_t script_frame()const{return collection.sceneHz?authoredFrames_:frames_;}
    unsigned virtual_rate()const{return unsigned(std::lround((std::clamp)(rate_,1.0,240.0)));}
    void script_button(uint16_t buttons,unsigned delay=65){script_=buttons;scriptAt_=script_frame()+delay;}
    void schedule_button(unsigned delay,uint16_t buttons){scheduled_[script_frame()+delay]=buttons;}
    void schedule_motion(unsigned delay,double counts){motion_[script_frame()+delay]=counts;}
    void schedule_axis(unsigned delay,int8_t x){axes_[script_frame()+delay]=x;}
    void combat_pattern(unsigned pattern){combatPattern_=pattern;}
    bool begin_frame()override{profiling::begin();profiling::Scope profile(profiling::input_media);
        if(bench_)benchStart_=SDL_GetTicksNS();
        if(active_||quit_)return false;
        if(journal.at_boundary()){if(resumeContinuation)resumeContinuation();journal.finish_replay();}
        if(!journal.replaying()&&!sampled_){if(!events())return false;sampled_=true;}
        std::array<uint32_t,8> input{};for(unsigned i=0;i<4;++i)input[i]=record_.words[i];input[4]=uint32_t(mouseDelta_);input[5]=reseed_;input[6]=mouseMode_;input[7]=(sampled_?1u:0u)|(virtualTouchRotary_?2u:0u);
        if(!journal.exchange(NativeServiceKind::input,input))return false;
        if(journal.replaying()){for(unsigned i=0;i<4;++i)record_.words[i]=input[i];mouseDelta_=int32_t(input[4]);reseed_=input[5]!=0;mouseMode_=input[6]!=0;sampled_=(input[7]&1)!=0;virtualTouchRotary_=(input[7]&2)!=0;}
        if(!media_.begin_frame())return false;auto reads=stream_.take_reads();pending_.insert(pending_.end(),reads.begin(),reads.end());active_=true;return true;
    }
    void commit_services()override{pending_.clear();media_.commit_frame();active_=false;reseed_=false;}
    void commit_frame()override{
        {profiling::Scope profile(profiling::host_commit);
        commit_services();++frames_;if(!stepScene_.referenceHz)++gameplayUpdates_;if(step_.divisions>1){if(stepScene_.referenceHz)++sceneFineFrames_;else ++fineFrames_;}
        if(collection.sceneHz){if(step_.legacy_boundary())++authoredFrames_;virtualClock_.advance(virtual_rate());}
        sampled_=false;
        auto blocks=audio_.take_audio();std::vector<int16_t> pcm;pcm.reserve(blocks.size()*128);
        for(auto& block:blocks)for(auto word:block){pcm.push_back(int16_t(word>>16));pcm.push_back(int16_t(word));}
        if(journal.replaying())return;
        if((!check_||timed_)&&!pcm.empty())volume::Put(device_,pcm.data(),pcm.size());
        for(auto it=collection.screenshots.begin();it!=collection.screenshots.end();){
            if(it->first==frames_){auto* picture=SDL_RenderReadPixels(renderer_,nullptr);if(picture){SDL_SaveBMP(picture,it->second.c_str());SDL_DestroySurface(picture);}it=collection.screenshots.erase(it);}else ++it;
        }
        if(presentThisFrame_){profiling::Scope profile(profiling::present);draw_overlay();if(!SDL_RenderPresent(renderer_))failed_=quit_=true;
            if(step_.divisions>1){if(!stepScene_.referenceHz)++finePresents_;presentationSchedule_.presented(SDL_GetTicksNS());}}
        if(bench_){auto now=SDL_GetTicksNS();std::fprintf(bench_,"%" PRIu64 ",%u,%u,%.6f,%.6f\n",frames_,step_.divisions,step_.index,double(now-(benchLast_?benchLast_:benchStart_))/1000000.,double(now-benchStart_)/1000000.);benchLast_=now;}
        if(profile_&&profiling::fence()&&presentThisFrame_){profiling::Scope profile(profiling::gpu_drain);if(!SDL_WaitForGPUIdle(SDL_GetGPURendererDevice(renderer_)))failed_=quit_=true;}
        if(!check_||timed_){uint64_t interval=uint64_t(1000000000.0/rate_);due_+=interval;auto now=SDL_GetTicksNS();if(step_.divisions==1&&due_<now)due_=now;}
        }
        if(mobile::performance.capture.recording()){
            mobile::performance.capture.append({profiling::data,frames_,0,profiling::caller,profiling::phase,profiling::session,profiling::scene,unsigned(stepScene_.kind),step_.divisions,step_.numerator,step_.index,presentThisFrame_});
            if(!profile_)profiling::data={};
        }
        if(profile_){auto now=SDL_GetTicksNS();profiling::emit(profile_,frames_,step_.divisions,step_.index,double(now-(profileLast_?profileLast_:now))/1000000.);profileLast_=now;}
    }
    void abort_frame()override{media_.abort_frame();active_=false;}
    bool poll_inputs(NativeFrameMemory& memory)override{profiling::Scope profile(profiling::input_media);
        memory.virtual_touch_rotary(virtualTouchRotary_);
        for(const auto& read:pending_)if(!media_.accept(read))return false;
        unsigned completed;if(!media_.deliver(memory,stream_,2048,completed))return false;
        if(reseed_){uint32_t position=uint32_t(int32_t(int8_t(record_.words[2]>>8)))&~1U;
            if(!memory.write32(0x806B9948,position)||!memory.write32(0x801133B4,0)||!memory.write32(0x801133B8,64)||!memory.write32(0x801133D8,0)||!memory.write32(0x806B992C,0))return false;}
        if(mouseMode_&&!memory.write32(0x801133B4,uint32_t(mouseDelta_)))return false;
        if(!write_session_byte(memory,0x8010BEF0,mouseMode_?32:0))return false;
        NativeControllers controllers(memory,{});return controllers.publish(1,record_);
    }
    bool video_sync(int32_t request,uint32_t& field)override{
        uint64_t ticks=frames_*5-fineFrames_*4;
        std::array<uint32_t,8> event{uint32_t(request),check_?uint32_t(collection.sceneHz?virtualClock_.events(60):ticks*60/120):uint32_t((SDL_GetTicksNS()-epoch_)*60/1000000000ULL)};
        if(!journal.exchange(NativeServiceKind::video,event)||event[0]!=uint32_t(request))return false;field=event[1];return request==-1;
    }
    bool audio_target(uint64_t current,uint64_t& target)override{
        target=check_&&!timed_?(collection.sceneHz?virtualClock_.next_events(virtual_rate(),500):(frames_*5-fineFrames_*4+(step_.divisions>1?1:5))*500/120):(SDL_GetTicksNS()-epoch_)*500/1000000000ULL+16;target=(std::max)(current,target);
        std::array<uint32_t,8> event{uint32_t(current),uint32_t(current>>32),uint32_t(target),uint32_t(target>>32)};
        if(!journal.exchange(NativeServiceKind::audio,event)||(uint64_t(event[0])|(uint64_t(event[1])<<32))!=current)return false;
        target=uint64_t(event[2])|(uint64_t(event[3])<<32);return true;
    }
    bool detect(CommandMemory& memory,uint32_t port)override{
        // This frontend exposes one sampled logical controller, backed by the
        // selected pad/keyboard or mouse path. Other ports are disconnected.
        NativeControllers controllers(memory,{});return controllers.publish(port,port==1?record_:NativeControllerPort{});
    }
    bool submit_picture(NativeFrameRenderer& pipeline,SDL_Renderer* renderer,t3knative::Picture picture,uint64_t serial,const SDL_FRect&,std::string& error)override{profiling::Scope profile(profiling::render_submit);
        if(journal.replaying())return pipeline.accept_without_draw(std::move(picture),serial,error);
        const auto presentNow=SDL_GetTicksNS();
        const bool late=(!check_||timed_)&&presentNow>due_+1000000000ULL/virtual_rate();
        presentThisFrame_=step_.divisions==1||presentationSchedule_.advance(presentNow,presentation_rate());
        bool screenshot=false;for(const auto& shot:collection.screenshots)screenshot|=shot.first==frames_+1;if(screenshot)presentThisFrame_=true;
        // Feedback is a property of the drawing operation order, not the
        // scene label. This also covers course/death/menu particles when
        // they use the same supported leading feedback composition.
        bool effectPicture=t3knative::SupportsTimeIntegratedFeedback(picture);
        auto feedback=!effectPicture||std::getenv("T3K_PINNED_TRANSITION_FEEDBACK")?t3knative::FeedbackSampling::pinned:std::getenv("T3K_CONTINUOUS_TRANSITION_FEEDBACK")?t3knative::FeedbackSampling::continuous:std::getenv("T3K_CLOCKED_TRANSITION_FEEDBACK")?t3knative::FeedbackSampling::clocked:t3knative::FeedbackSampling::timeIntegrated;

        if(feedback==t3knative::FeedbackSampling::pinned&&step_.divisions>1&&
           skip_pinned_fine_picture(step_.legacy_boundary(),presentThisFrame_,late,screenshot)){
            presentThisFrame_=false;return pipeline.accept_without_draw(std::move(picture),serial,error);
        }
        int outW=0,outH=0;SDL_GetRenderOutputSize(renderer,&outW,&outH);
        if(outW<=0||outH<=0){error="Invalid render output size";return false;}
#ifdef SDL_PLATFORM_ANDROID
        native_display_aspect=float(outW)/outH;
#endif
        bool original=settings::Num("native_view",1)==0;
        int cap=int(settings::Num("resolution",0)),height=cap>0?(std::min)(cap,outH):outH;
        int width=(std::max)(1,int(double(outW)*height/outH));
        if(original){width=360;height=240;}
        float aspect=original?4.f/3:native_aspect_ratio();
        if(step_.divisions>1&&step_.index&&scene_){width=sceneWidth_;height=sceneHeight_;original=presentationOutput_;aspect=sceneAspect_;}
        sceneAspect_=aspect;
        if(!scene_||sceneWidth_!=width||sceneHeight_!=height){
            if(scene_)SDL_DestroyTexture(scene_);
            scene_=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_TARGET,width,height);
            sceneWidth_=width;sceneHeight_=height;
            if(!scene_){error=SDL_GetError();return false;}
            SDL_SetTextureBlendMode(scene_,SDL_BLENDMODE_NONE);SDL_SetTextureScaleMode(scene_,SDL_SCALEMODE_LINEAR);
        }
#ifdef SDL_PLATFORM_ANDROID
        t3knative::SetLineStyle(!mobile::ui.original&&settings::Num("android_sharp",1)!=0,
#else
        t3knative::SetLineStyle(!original&&settings::Num("sharp_vectors",1)!=0,
#endif
            float(settings::Num("sharp_core",0.35)),float(settings::Num("sharp_glow",0.4)),float(settings::Num("sharp_max_size",100)));
        bool outputNeeded=presentThisFrame_||timingTrace_.requires_display();
        SDL_SetRenderTarget(renderer,scene_);if(outputNeeded){SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderClear(renderer);}
        SDL_FRect wide=original?SDL_FRect{0,0,float(width),float(height)}:native_aspect_fit(float(width),float(height),aspect);
        float h=(std::min)(wide.h,wide.w*0.75f),w=h*4/3;
        SDL_FRect dst{wide.x+(wide.w-w)/2,wide.y+(wide.h-h)/2,w,h};
        bool expanded=!original&&wide.w>w+1;
        if(collection.sceneHz&&expanded&&settings::Num("native_wide_hud",1)!=0&&native_hud_layout_scene(stepScene_.kind))
            apply_native_hud_layout(picture,(wide.w-w)*180.f/w);
        pipeline.set_view(expanded?&wide:nullptr);

        bool ok=step_.divisions>1?pipeline.submit_simulation_picture(renderer,std::move(picture),serial,dst,step_.index,step_.divisions,error,step_.numerator,feedback,outputNeeded):pipeline.submit_picture(renderer,std::move(picture),serial,dst,error);
        if(ok)timingTrace_.display(frames_,renderer,step_,stepScene_);
        SDL_SetRenderTarget(renderer,nullptr);
        if(!ok)return false;
        if(step_.divisions>1&&!stepScene_.referenceHz)++fineDraws_;
        presentationOutput_=original;
        if(!presentThisFrame_)return true;
        SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderClear(renderer);crt::LoadSettings();if(profile_&&crt::Mode()!=0){error="Profiling requires CRT disabled";return false;}
        SDL_FRect output=native_aspect_fit(float(outW),float(outH),original?4.f/3:float(sceneWidth_)/sceneHeight_);
        crt::DrawPicture(renderer,scene_,output,360,240);return true;
    }
    void published_picture(const t3knative::Picture& picture,NativeFrameMemory& memory,bool gameplay)override{
        if(profiling::enabled()){auto& p=profiling::data;p.segments=unsigned(picture.segs.size());p.blobs=unsigned(picture.blobs.size());p.glyphs=unsigned(picture.glyphs.size());p.ops=unsigned(picture.ops.size());auto bank=memory.bank(NativeFrameMemory::system);auto* lives=bank.data()+0xBAC7C;profiling::lives=uint32_t(lives[0])<<24|uint32_t(lives[1])<<16|uint32_t(lives[2])<<8|lives[3];}
        if(!journal.replaying()){
            auto trace=stepScene_;if(timing_profile()&&!trace.referenceHz){trace=activeTiming.cadence(SceneTimingKind::none,true);}
            timingTrace_.picture(frames_,gameplay,picture,memory,step_,trace);
        }
        bool zoom=false,web=false;for(const auto& op:picture.ops){zoom|=op.kind==t3knative::Op::kZoom;web|=op.kind==t3knative::Op::kWeb;}
        uint32_t position=0,flags=0,slotPosition=0;
        bool claw=false;
        if(web&&memory.read32(0x800DC100,position)){
            for(uint32_t at=0x8003C000;at<0x80040000;at+=4){
                if(memory.read32(at+12,flags)&&flags==0x80000401&&memory.read32(at,slotPosition)&&slotPosition==position){claw=true;break;}
            }
        }
        auto clamp=[](double value){return (std::clamp)(value,15.0,60.0);};
        double play=clamp(settings::Num("game_speed",21)),warp=settings::Num("warp_speed",60),menus=settings::Num("menu_speed",30);
        double target=stepScene_.referenceHz?stepScene_.sample_hz():timing_profile()?gameplay_rate():step_.divisions>1?120:zoom&&!web?(warp>0?clamp(warp):play):web&&claw?play:menus>0?clamp(menus):play;
        auto now=SDL_GetTicksNS();
        if(!speedTime_){rate_=target;speedFrom_=target;speedTo_=target;}
        if(target!=speedTo_){speedFrom_=rate_;speedTo_=target;}
        double seconds=(std::clamp)(settings::Num("warp_ramp",0.5),0.0,2.0);
        double step=timing_profile()?240:step_.divisions>1?120:seconds>0?(std::max)(std::abs(speedTo_-speedFrom_),1.0)*(now-speedTime_)*1e-9/seconds:60;
        if(rate_<speedTo_)rate_=(std::min)(speedTo_,rate_+step);else rate_=(std::max)(speedTo_,rate_-step);
        speedTime_=now;
        if(!journal.replaying()&&web&&settings::Num("cheat_inf_lives",0)!=0){uint32_t lives;if(memory.read32(0x800BAC7C,lives)&&(lives==1||lives==2))memory.write32(0x800BAC7C,3);}
        // Scores are the only inherited helper that writes through a RAM view.
        // Protect both writable regions with the native phase journal first.
        std::vector<uint32_t> scores;std::array<uint32_t,8> event{};memory.read32(0x800BAC7C,event[0]);
        if(!journal.replaying()){
            memory.edit_words(NativeFrameMemory::system,0x113420,32,[](auto){});
            memory.edit_words(NativeFrameMemory::system,0x10C3A0,0x1A0,[&](auto){auto bank=memory.bank(NativeFrameMemory::system);t3kscores::AfterField(const_cast<uint8_t*>(bank.data()),bank.size());});
            uint32_t v;for(uint32_t at=0x80113420;at<0x80113440;at+=4){memory.read32(at,v);scores.push_back(v);}
            for(uint32_t at=0x8010C3A0;at<0x8010C540;at+=4){memory.read32(at,v);scores.push_back(v);}
        }
        if(!journal.exchange(NativeServiceKind::scores,event,&scores)||scores.size()!=112){failed_=quit_=true;return;}
        if(journal.replaying()){
            memory.write32(0x800BAC7C,event[0]);
            unsigned i=0;for(uint32_t at=0x80113420;at<0x80113440;at+=4)memory.write32(at,scores[i++]);
            for(uint32_t at=0x8010C3A0;at<0x8010C540;at+=4)memory.write32(at,scores[i++]);
        }
    }
    void name_entry(bool active)override{naming_=active;if(active&&check_)std::printf("Native original name entry at frame %" PRIu64 "\n",frames_);}
private:
    std::FILE* profile_=nullptr;uint64_t profileLast_=0;
    std::FILE* bench_=nullptr;uint64_t benchStart_=0,benchLast_=0;
    bool events(){
        if(check_&&bench_){if(const char* limit=std::getenv("T3K_BENCH_FRAMES"))if(frames_>=std::strtoull(limit,nullptr,10)){quit_=true;return false;}}
        if(check_&&collection.fineCheckLimit&&gameplayUpdates_>=collection.fineCheckLimit){quit_=true;std::printf("Native bounded soak: %" PRIu64 " gameplay updates, %" PRIu64 " fine steps, %" PRIu64 " total pictures, %" PRIu64 " audio blocks.\n",gameplayUpdates_,fineFrames_,frames_,audio_.completed_blocks());if(collection.sceneHz)std::printf("Scene timing: %" PRIu64 " fine scene samples, %" PRIu64 " authored frames, %" PRIu64 " virtual clock units\n",sceneFineFrames_,authoredFrames_,virtualClock_.ticks());return false;}
        if(collection.restartAt&&frames_==*collection.restartAt){collection.restartAt.reset();std::fprintf(stderr,"Native restart at frame %" PRIu64 "\n",frames_);throw NativeRestart{};}
        for(auto it=collection.stateTests.begin();it!=collection.stateTests.end();){
            if(it->first==frames_){int action=it->second;it=collection.stateTests.erase(it);if(stateAction)stateAction(action);}
            else ++it;
        }
        if(timed_&&(collection.logicHz==120?gameplayUpdates_>=(timing_profile()?10*gameplay_rate():1200):frames_>=700)){
            quit_=true;uint64_t elapsed=fineActiveNs_+((step_.divisions>1||timing_profile())&&!stepScene_.referenceHz?SDL_GetTicksNS()-fineWindowStart_:0);
            std::printf("Live clock/audio check: %" PRIu64 " frames, %" PRIu64 " fine steps, %.3f active seconds, %.2f simulation Hz, %" PRIu64 " fine displays, %" PRIu64 " fine history draws, %" PRIu64 " audio blocks, %d bytes queued.\n",frames_,fineFrames_,elapsed*1e-9,elapsed?gameplayUpdates_*1e9/elapsed:0,finePresents_,fineDraws_,audio_.completed_blocks(),SDL_GetAudioStreamQueued(device_));return false;
        }
        for(;;){
#ifdef SDL_PLATFORM_ANDROID
            SDL_Event event;while(SDL_PollEvent(&event)){pads::HandleEvent(event);mobile_event(event);}
            pad_=pads::Current();if(quit_)return false;
            if(!display_.ready(renderer_,window_))mobile::ui.open=true;
            if(mobile::ui.open||!display_.visible()||display_.pending()){
                auto start=SDL_GetTicksNS();pauseStart_=start;touch_.clear();SDL_PauseAudioStreamDevice(device_);
                while((mobile::ui.open||!display_.visible()||display_.pending())&&!quit_){
                    while(SDL_PollEvent(&event)){pads::HandleEvent(event);mobile_event(event);}
                    mobile::performance.poll();mobile::ui.performanceNote=mobile::performance.status;
                    if(display_.ready(renderer_,window_)){int w=0,h=0;SDL_GetRenderOutputSize(renderer_,&w,&h);if(stateSlotInfo)mobile::ui.slotNote=stateSlotInfo();mobile::ui.draw(renderer_,w,h);SDL_RenderPresent(renderer_);}
                    SDL_Delay(display_.visible()?16:30);
                }
                auto paused=SDL_GetTicksNS()-start;profiling::exclude_pause(paused);pauseStart_=0;epoch_+=paused;due_+=paused;presentationSchedule_.pause(paused);if(step_.divisions>1)fineWindowStart_+=paused;
                SDL_ResumeAudioStreamDevice(device_);suppress_=true;touch_.clear();reseed_=true;if(quit_)return false;
            }
#else
            SDL_Event event;while(SDL_PollEvent(&event)){
                pads::HandleEvent(event);
                if(event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat){if(event.key.scancode==SDL_SCANCODE_F11)toggle_fullscreen();if(event.key.scancode==SDL_SCANCODE_F5)settings::Reload();
                    if(event.key.scancode==SDL_SCANCODE_F4)settings::Save("show_rates",settings::Num("show_rates",0)==0?"1":"0");
                    if(event.key.scancode==SDL_SCANCODE_F7)settings::Save("native_view",settings::Num("native_view",1)==0?"1":"0");}
                if(event.type==SDL_EVENT_QUIT)quit_=true;
                if(event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat&&event.key.scancode==SDL_SCANCODE_ESCAPE){if(menu::IsOpen())menu::Close();else menu::Open();}
                if(event.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN&&event.gbutton.button==SDL_GAMEPAD_BUTTON_GUIDE){if(menu::IsOpen())menu::Close();else menu::Open();}
                if(event.type==SDL_EVENT_WINDOW_FOCUS_LOST&&!check_)menu::Open();
            }
            pad_=pads::Current();
            if(quit_)return false;
            if(menu::IsOpen()){
                auto start=SDL_GetTicksNS();pauseStart_=start;SDL_SetWindowRelativeMouseMode(window_,false);SDL_PauseAudioStreamDevice(device_);
                bool waitRelease=true;menu::Update({},SDL_GetTicksNS());
                while(menu::IsOpen()&&!quit_){
                    while(SDL_PollEvent(&event)){pads::HandleEvent(event);if(event.type==SDL_EVENT_QUIT)quit_=true;
                        if(event.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN&&event.gbutton.button==SDL_GAMEPAD_BUTTON_GUIDE)menu::Close();
                        if(event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat&&event.key.scancode==SDL_SCANCODE_F11)toggle_fullscreen();
                    }pad_=pads::Current();
                    auto nav=menu::ReadNav(pad_,SDL_GetKeyboardState(nullptr));
                    if(waitRelease){bool held=nav.up||nav.down||nav.left||nav.right||nav.ok||nav.back||nav.cancel||controls::Held(pad_)!=0;nav={};waitRelease=held;}
                    uint32_t held=controls::Held(pad_),pressed=waitRelease?0:held&~bindHeld_;bindHeld_=held;
                    for(int i=0;i<controls::kButtonCount;++i)if(pressed&(1U<<i)){nav.new_button=i;break;}
                    int action=menu::Update(nav,SDL_GetTicksNS());
                    if(action==menu::kToggleFullscreen)toggle_fullscreen();
                    if((action==menu::kSaveState||action==menu::kLoadState)&&stateAction)stateAction(action);
                    if(action==t3k_menu::kRestart)throw NativeRestart{};
                    if(action==menu::kQuit)quit_=true;
                    int w,h;SDL_GetRenderOutputSize(renderer_,&w,&h);menu::Draw(renderer_,w,h);SDL_RenderPresent(renderer_);SDL_Delay(8);
                }
                auto paused=SDL_GetTicksNS()-start;profiling::exclude_pause(paused);pauseStart_=0;epoch_+=paused;due_+=paused;presentationSchedule_.pause(paused);if(step_.divisions>1)fineWindowStart_+=paused;SDL_ResumeAudioStreamDevice(device_);suppress_=true;mouse_.clear_motion();reseed_=true;
                if(quit_)return false;
            }
#endif
            if((check_&&!timed_)||SDL_GetTicksNS()>=due_)break;
            {profiling::Scope wait(profiling::pacing);SDL_Delay(1);}
        }
#ifdef SDL_PLATFORM_ANDROID
        touch_.enable(mobile::ui.touch,mobile::ui.controller);
        touch_.mode(mobile::ui.gestures?NativeTouchInput::Mode::gestures:NativeTouchInput::Mode::buttons);
        touch_.direction(mobile::ui.joystick?NativeTouchInput::Direction::joystick:NativeTouchInput::Direction::slide);
        bool mouse=touch_.source()==NativeTouchInput::Source::touch;
        virtualTouchRotary_=mouse&&touch_.joystick_boost_active();
        bool changed=touch_.take_changed();if(changed||mouse!=mouseMode_){reseed_=true;suppress_=false;mouseMode_=mouse;}
        if(mouseMode_){auto previous=uint8_t(record_.words[2]>>8);uint32_t multiplier=1;if(inputMemory_)inputMemory_->read32(0x801133BC,multiplier);uint32_t jumpScale=0x1000000;if(inputMemory_)inputMemory_->read32(0x800BA2EC,jumpScale);touch_.jump_airborne(jumpScale!=0x1000000);record_=touch_.sample(step_.fraction(),multiplier);mouseDelta_=changed?0:native_relative_direction(previous,uint8_t(record_.words[2]>>8));}
        else{auto input=touch_.controller_enabled()?sample_sdl_pad(pad_):NativePadSample{};
            input.leftX=shape_stick_axis(input.leftX,settings::Num("t3k_stick_curve",2.5),settings::Num("t3k_input_gain",1));
            input.leftY=shape_stick_axis(input.leftY,settings::Num("t3k_stick_curve",2.5),settings::Num("t3k_input_gain",1));
            input.held&=pad_button(PadButton::back)|pad_button(PadButton::up)|pad_button(PadButton::down)|pad_button(PadButton::left)|pad_button(PadButton::right);
            record_=native_pad_record(input);if(touch_.controller_enabled())record_.words[1]|=uint32_t(t3k_menu::NuonButtons(controls::Held(pad_)))<<16;
        }
        mobile::ui.pressedButtons=mouseMode_?record_.words[1]>>16:0;
#else
        virtualTouchRotary_=false;
        bool mouse=settings::Str("controller","auto")=="mouse";
        if(mouse!=mouseMode_){mouseMode_=mouse;suppress_=true;mouse_.clear_motion();reseed_=true;}
        SDL_SetWindowRelativeMouseMode(window_,mouseMode_&&!check_);
        if(mouseMode_){uint8_t previous=uint8_t(record_.words[2]>>8)&0xFE;if(!sample_sdl_mouse(mouse_,!check_,record_,settings::Num("t3k_input_gain",1)))return false;
            // Relative host motion already has an unambiguous direction. Seed
            // the hardware decoder's direction latch to avoid its zero-history
            // wrap quirk; gameplay still uses its original sensitivity/clamp.
            mouseDelta_=native_relative_direction(previous,uint8_t(record_.words[2]>>8));
            if(check_){if(auto it=motion_.find(script_frame());it!=motion_.end()&&(!collection.sceneHz||step_.index==0))mouse_.add_motion(it->second);if(combatPattern_&&step_.divisions>1)mouse_.add_motion(fineFrames_%(15*gameplay_rate())<15*gameplay_rate()/2?240.0/gameplay_rate():-240.0/gameplay_rate());record_=mouse_.sample({true});mouseDelta_=native_relative_direction(previous,uint8_t(record_.words[2]>>8));}
            const bool* keys=SDL_GetKeyboardState(nullptr);uint32_t buttons=record_.words[1]>>16;
            if(keys[SDL_SCANCODE_RETURN])buttons|=0x2000;
            if(keys[SDL_SCANCODE_UP])buttons|=0x200;if(keys[SDL_SCANCODE_DOWN])buttons|=0x800;
            if(keys[SDL_SCANCODE_LEFT])buttons|=0x400;if(keys[SDL_SCANCODE_RIGHT])buttons|=0x100;
            record_.words[1]=(record_.words[1]&65535)|(buttons<<16);
        }else {
            // Preserve native signed analog axes and keyboard / d-pad / Back.
            // The collection remaps only its eleven bindable physical buttons.
            auto keyboard=native_pad_record(sample_sdl_pad(nullptr,SDL_GetKeyboardState(nullptr)));
            auto input=sample_sdl_pad(pad_);input.held&=pad_button(PadButton::back)|pad_button(PadButton::up)|pad_button(PadButton::down)|pad_button(PadButton::left)|pad_button(PadButton::right);
            input.leftX=shape_stick_axis(input.leftX,settings::Num("t3k_stick_curve",2.5),settings::Num("t3k_input_gain",1));
            input.leftY=shape_stick_axis(input.leftY,settings::Num("t3k_stick_curve",2.5),settings::Num("t3k_input_gain",1));
            input.connected=true;record_=native_pad_record(input);
            record_.words[1]|=keyboard.words[1]|uint32_t(t3k_menu::NuonButtons(controls::Held(pad_)))<<16;
        }
#endif
        if(check_&&combatPattern_&&(step_.divisions>1||timing_profile())&&!stepScene_.referenceHz){
            uint64_t tick=timing_profile()&&!activeTiming.highFramerate?gameplayUpdates_:(timing_profile()?fineFrames_*activeTiming.rates[0]/gameplay_rate():fineFrames_/5);unsigned pattern=*combatPattern_;
            uint16_t buttons=uint16_t((pattern==1?0:0x4000)|(pattern==2||mouseMode_?0:(tick%180<90?0x100:0x400))|(tick%120<45?(mouseMode_?0x1000:0x10):0)|(pattern==3&&fineFrames_%(10*gameplay_rate())==0?8:0));
            if(pattern==4){buttons=uint16_t(0x4000|(tick%120<60?(mouseMode_?0x1000:0x10):0));if(!mouseMode_)record_.words[1]=(record_.words[1]&~0xFF00U)|(uint32_t(uint8_t(tick%360<180?80:-80))<<8);}
            record_.words[1]|=uint32_t(buttons)<<16;
        }
        if(script_frame()==scriptAt_)record_.words[1]|=uint32_t(script_)<<16;
        if(auto it=scheduled_.find(script_frame());it!=scheduled_.end())record_.words[1]|=uint32_t(it->second)<<16;
        if(auto it=axes_.find(script_frame());it!=axes_.end())record_.words[1]=(record_.words[1]&~0xFF00U)|(uint32_t(uint8_t(it->second))<<8);
        if(check_&&naming_&&script_frame()%4==1)record_.words[1]|=0x40000000;
        if(suppress_&&check_)suppress_=false;
        if(suppress_){bool held=(record_.words[1]>>16)!=0;record_.words[1]=0;mouseDelta_=0;suppress_=held;}
        return true;
    }
#ifdef SDL_PLATFORM_ANDROID
    NativeTouchInput touch_;mobile::DisplayRecovery display_;
    void mobile_event(const SDL_Event& event){
        if(event.type==SDL_EVENT_QUIT){quit_=true;return;}
        if(event.type==SDL_EVENT_WILL_ENTER_BACKGROUND){display_.background();mobile::ui.open=true;mobile::ui.cancel_pointer();touch_.clear();return;}
        if(event.type==SDL_EVENT_DID_ENTER_FOREGROUND){display_.foreground((SDL_GetWindowFlags(window_)&SDL_WINDOW_INPUT_FOCUS)!=0);return;}
        if(event.type==SDL_EVENT_WINDOW_FOCUS_GAINED&&event.window.windowID==SDL_GetWindowID(window_)){display_.focus(true);return;}
        if(event.type==SDL_EVENT_WINDOW_FOCUS_LOST&&event.window.windowID==SDL_GetWindowID(window_)){display_.focus(false);mobile::ui.open=true;mobile::ui.cancel_pointer();touch_.clear();return;}
        int w=0,h=0;SDL_GetRenderOutputSize(renderer_,&w,&h);mobile::Action action;
        touch_.direction(mobile::ui.joystick?NativeTouchInput::Direction::joystick:NativeTouchInput::Direction::slide);
        touch_.viewport(w,h);touch_.mode(mobile::ui.gestures?NativeTouchInput::Mode::gestures:NativeTouchInput::Mode::buttons);
        if(mobile::ui.event(event,w,h,action)){
            touch_.clear();
            if(action==mobile::Action::recordPerformance){if(mobile::ui.recording)mobile::performance.start(window_,renderer_);else mobile::performance.stop();mobile::ui.recording=mobile::performance.capture.recording();}
            if(action==mobile::Action::savePerformance)mobile::performance.save(window_);
            if((action==mobile::Action::saveState||action==mobile::Action::loadState)&&stateAction)stateAction(action==mobile::Action::saveState?menu::kSaveState:menu::kLoadState);
            if(action==mobile::Action::restart)throw NativeRestart{};
            if(action==mobile::Action::quit)quit_=true;return;
        }
        if(event.type==SDL_EVENT_FINGER_DOWN)touch_.down(event.tfinger.fingerID,event.tfinger.x,event.tfinger.y,event.tfinger.timestamp);
        if(event.type==SDL_EVENT_FINGER_MOTION)touch_.motion(event.tfinger.fingerID,event.tfinger.x,event.tfinger.y,settings::Num("android_touch_gain",1));
        if(event.type==SDL_EVENT_FINGER_UP){touch_.motion(event.tfinger.fingerID,event.tfinger.x,event.tfinger.y,settings::Num("android_touch_gain",1));touch_.up(event.tfinger.fingerID,event.tfinger.timestamp);}
        if(event.type==SDL_EVENT_FINGER_CANCELED)touch_.cancel(event.tfinger.fingerID);
        if(event.type==SDL_EVENT_GAMEPAD_REMOVED&&!SDL_HasGamepad()&&!mobile::ui.touch){mobile::ui.touch=true;settings::Save("android_touch","1");}
        if(event.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN)touch_.controller_button(true);
        if(event.type==SDL_EVENT_GAMEPAD_AXIS_MOTION)touch_.controller_axis(event.gaxis.axis,event.gaxis.value);
    }
#endif
    void draw_overlay(){
        auto now=SDL_GetTicksNS();++displayFrames_;
        if(!rateFrom_){rateFrom_=now;rateFrames_=frames_;}
        if(now-rateFrom_>=1000000000ULL){
            char label[100];double seconds=(now-rateFrom_)*1e-9;
            std::snprintf(label,sizeof(label),"%.1f pictures/s  %.1f presents/s",(frames_-rateFrames_)/seconds,displayFrames_/seconds);
            rateLabel_=label;rateFrom_=now;rateFrames_=frames_;displayFrames_=0;
        }
        int w=0,h=0;SDL_GetRenderOutputSize(renderer_,&w,&h);
        if(settings::Num("show_rates",0)!=0)pixfont::Text(renderer_,rateLabel_,10,10,2,{1,0.3f,1},1,-1,0);
#ifdef SDL_PLATFORM_ANDROID
        if(touch_.source()==NativeTouchInput::Source::touch&&touch_.touch_enabled()&&!mobile::ui.gestures)mobile::ui.draw(renderer_,w,h,true);
#else
        menu::DrawToast(renderer_,w,h,now);
#endif
    }
    uint64_t rateFrom_=0,rateFrames_=0,displayFrames_=0;std::string rateLabel_="Native Tempest 3000";
    void toggle_fullscreen(){bool value=(SDL_GetWindowFlags(window_)&SDL_WINDOW_FULLSCREEN)==0;if(SDL_SetWindowFullscreen(window_,value))settings::Save("fullscreen",value?"1":"0");}
    bool presentationOutput_=false;
    SDL_Texture* scene_=nullptr;int sceneWidth_=0,sceneHeight_=0;float sceneAspect_=4.f/3;
    uint32_t bindHeld_=0;double rate_=24,speedFrom_=24,speedTo_=24;uint64_t speedTime_=0,pauseStart_=0;
    NativeSceneClock virtualClock_;uint64_t authoredFrames_=0,sceneFineFrames_=0;SceneCadence pendingScene_{},stepScene_{};
    NativeTimingTrace timingTrace_{collection.timingTrace};
    NativeFrameMemory* inputMemory_=nullptr;bool virtualTouchRotary_=false;
    SimulationStep step_{};uint64_t fineFrames_=0,gameplayUpdates_=0;bool presentThisFrame_=true;
    uint64_t fineWindowStart_=0,fineActiveNs_=0;
    NativePresentationSchedule presentationSchedule_;
    uint64_t finePresents_=0,fineDraws_=0;
    std::optional<unsigned> combatPattern_;
    NativeMedia& media_;NativeAudioStreamQueue& stream_;NativeAudioBackend& audio_;SDL_Window* window_;SDL_Renderer* renderer_;SDL_AudioStream* device_=nullptr;SDL_Gamepad* pad_=nullptr;
    NativeMouseSpinner mouse_;NativeControllerPort record_{};std::vector<NiseStreamRead> pending_;
    std::map<uint64_t,uint16_t> scheduled_;
    std::map<uint64_t,double> motion_;
    std::map<uint64_t,int8_t> axes_;
    uint64_t frames_=0,epoch_=0,due_=0,scriptAt_=0;uint16_t script_=0;int mouseDelta_=0;bool check_=false,timed_=false,active_=false,quit_=false,sampled_=false,mouseMode_=false,suppress_=false,reseed_=false,naming_=false,failed_=false;
};
}
