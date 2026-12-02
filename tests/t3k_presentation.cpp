#include "../src/t3k_runtime/native_presentation_schedule.h"
#include <cstdio>
#include <cstdlib>
using namespace tempest_native;
static void need(bool ok,const char* why){if(!ok){std::fprintf(stderr,"presentation: %s\n",why);std::exit(1);}}
int main(){
    for(unsigned hz:{24u,30u,40u,60u,120u}){
        NativePresentationSchedule clock;clock.reset(0);unsigned shown=0;
        for(unsigned i=0;i<1200;++i){uint64_t now=uint64_t(i)*1000000000/120;if(clock.advance(now,hz)){++shown;clock.presented(now);}}
        need(shown==hz*10,"configured display cadence over 120 Hz updates");
    }
    {NativePresentationSchedule clock;clock.reset(0);need(clock.advance(0,60),"first picture eligible");clock.presented(1000000000);
     need(clock.advance(1000000001,60),"blocked swap permits the next ready picture");clock.presented(1000000001);
     need(!clock.advance(1000000002,60),"expired display slots do not cause a burst");}
    {NativePresentationSchedule clock;clock.reset(0);clock.advance(0,60);clock.presented(0);clock.pause(1000000000);
     need(!clock.advance(1000000000,60),"pause preserves next display time");need(clock.advance(1016666667,60),"resume preserves next display interval");}
    {NativePresentationSchedule clock;clock.reset(0);for(unsigned i=0;i<100;++i){need(clock.advance(i,0),"uncapped admits all pictures");clock.presented(i);}}
    // SDL records feedback updates without submitting their GPU work until
    // RenderPresent. Model CPU encoding separately from deferred GPU execution.
    // Long swaps must not cause 100 ms of CPU updates to accumulate in a batch.
    for(uint64_t gpuWork:{15000000ULL,40000000ULL}){
      NativePresentationSchedule clock;clock.reset(0);
      uint64_t now=0,due=0;unsigned shown=0,queued=0,maxBatch=0;
      for(unsigned i=0;i<1200;++i){now=std::max(now,due)+4600000;++queued;
        if(clock.advance(now,60)){
          maxBatch=std::max(maxBatch,queued);now+=queued*gpuWork;
          queued=0;++shown;clock.presented(now);
        }
        due=uint64_t(i+1)*1000000000/120;
      }
      std::printf("Deferred GPU model: %.1f ms/sample, %u displays, largest batch %u samples\n",gpuWork/1e6,shown,maxBatch);
      need(shown==1200&&maxBatch==1,"GPU overload submits and displays each ready feedback sample");
    }
    // Slow CPU work cannot starve presentation either; no simulation-lateness
    // gate is allowed to decide that the next display is perpetually too late.
    for(uint64_t cpuWork:{9000000ULL,12000000ULL}){
      NativePresentationSchedule clock;clock.reset(0);uint64_t now=0;unsigned shown=0;
      for(unsigned i=0;i<1200;++i){now+=cpuWork;if(clock.advance(now,60)){++shown;now+=15000000;clock.presented(now);}}
      need(shown==1200,"overloaded CPU still displays each ready picture after a blocked swap");
    }
    // Ordinary gameplay must keep processing input/logic while optional pinned
    // drawings recover from a slow swap. Integrated effects are covered above
    // and deliberately do not call this admission rule.
    {NativePresentationSchedule clock;clock.reset(0);uint64_t now=0,due=0;unsigned shown=0,boundaries=0;
     for(unsigned i=0;i<1200;++i){now=std::max(now,due)+2300000;
       bool selected=clock.advance(now,60),boundary=i%5==4;
       if(!skip_pinned_fine_picture(boundary,selected,now>due+8333333,false)){
         now+=1600000;
         if(boundary)++boundaries;
         if(selected){++shown;now+=15000000;clock.presented(now);}
       }
       due=uint64_t(i+1)*1000000000/120;
     }
     std::printf("Pinned gameplay model: 1200 updates, %u displays, %u authored boundary draws, %.3f seconds\n",shown,boundaries,now/1e9);
     need(now<10200000000ULL&&shown>300&&boundaries==240,"slow pinned drawing preserves full-rate logic and every authored boundary");
     need(!skip_pinned_fine_picture(false,true,true,true),"forced screenshots survive lateness");
     need(!skip_pinned_fine_picture(true,false,true,false),"authored history boundary survives lateness and display capping");
    }
    std::puts("Presentation scheduling: cadence, blocked swap, pause, uncapped, deferred GPU and pinned gameplay overload passed");
}
