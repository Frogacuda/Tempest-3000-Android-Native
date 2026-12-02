#pragma once
#include "native_profile.h"
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <algorithm>
namespace tempest_native::profiling {
// Opt-in, bounded memory recording. No formatting, file I/O or GPU waits while
// playing. Detailed per-word counters/texture hashes remain desktop-only.
class LiveCapture {
public:
    static constexpr size_t capacity=8192;
    struct Sample {
        Data costs;uint64_t frame=0,interval=0;unsigned caller=0,phase=0,session=0,scene=0,kind=0;
        unsigned divisions=1,numerator=1,index=0;bool presented=false;
    };
    bool recording()const{return recording_;}
    size_t size()const{return samples_.size();}
    void start(std::string metadata){
        stop();metadata_=std::move(metadata);samples_.clear();samples_.reserve(capacity);next_=0;last_=lastPause_=0;
        recording_=captureEnabled=true;data={};collecting=true;
    }
    void stop(){recording_=captureEnabled=false;collecting=detailed();}
    void append(Sample sample,uint64_t now=SDL_GetTicksNS()){
        if(!recording_)return;
        uint64_t paused=excludedPause-lastPause_;
        sample.interval=last_&&now>=last_+paused?now-last_-paused:0;last_=now;lastPause_=excludedPause;
        // First boundary starts a complete measurement interval after UI input.
        if(!sample.interval)return;
        if(samples_.size()<capacity)samples_.push_back(std::move(sample));
        else{samples_[next_]=std::move(sample);next_=(next_+1)%capacity;}
    }
    std::string report()const{
        std::ostringstream out;out.imbue(std::locale::classic());out<<std::fixed<<std::setprecision(6);
        out<<"# Tempest Android performance report v1\n"<<metadata_;
        out<<"# Optional recording; CPU/driver wall-time scopes, not isolated GPU timestamps.\n"
              "# No per-word counters, texture hashing, GPU fences or file writes while playing.\n"
              "# Recent updates only; menu/background pauses excluded; pacing listed separately.\n"
              "# Contains performance/settings metadata; no disc assets, save data or paths.\n";
        out<<"frame,caller,phase,session,scene,kind,divisions,numerator,substep,presented,interval_ms,segments,blobs,glyphs,ops,feedback_samples,fused_feedback_samples";
        for(auto name:names)out<<','<<name<<"_ms";out<<'\n';
        for(size_t i=0;i<samples_.size();++i){const auto& s=samples_[(next_+i)%samples_.size()];const auto& d=s.costs;
            out<<s.frame<<','<<s.caller<<','<<s.phase<<','<<s.session<<','<<s.scene<<','<<s.kind<<','<<s.divisions<<','<<s.numerator<<','<<s.index<<','<<s.presented<<','<<s.interval/1e6<<','<<d.segments<<','<<d.blobs<<','<<d.glyphs<<','<<d.ops<<','<<d.feedbackSamples<<','<<d.fusedFeedbackSamples;
            for(auto ns:d.ns)out<<','<<ns/1e6;out<<'\n';
        }
        return out.str();
    }
private:
    bool recording_=false;size_t next_=0;uint64_t last_=0,lastPause_=0;
    std::string metadata_;std::vector<Sample> samples_;
};
}
