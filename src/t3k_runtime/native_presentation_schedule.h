#pragma once
#include <algorithm>
#include <cstdint>
namespace tempest_native {
// Pinned history has no incremental feedback to accumulate between authored
// boundaries. Its optional intermediate drawings may be omitted to let logic
// and input catch up after a blocked swap. Never use this for integrated
// feedback: those samples must still be encoded and submitted.
inline bool skip_pinned_fine_picture(bool boundary,bool selected,bool late,bool forced){
    return !boundary&&!forced&&(!selected||late);
}
// Cap presentation by wall time, discarding expired display slots. Simulation
// lateness is deliberately NOT an admission criterion: SDL's GPU renderer only
// submits its recorded feedback work at RenderPresent. Hiding late pictures
// can therefore defer the GPU work that we need in order to make progress.
class NativePresentationSchedule {
public:
    void reset(uint64_t now){next_=now;cap_=0;initialized_=false;}
    void pause(uint64_t ns){next_+=ns;}
    bool advance(uint64_t now,unsigned cap){
        if(!initialized_||cap_!=cap){cap_=cap;initialized_=true;next_=now;}
        return !cap_||now>=next_;
    }
    void presented(uint64_t completed){
        // A blocked swap may expire many slots. Discard them, but do not add
        // another full display interval after the wait: the next ready picture
        // may already be due. This also keeps heavy feedback batches short.
        if(cap_)next_=std::max<uint64_t>(next_+1000000000ULL/cap_,completed);
    }
private:
    uint64_t next_=0;unsigned cap_=0;bool initialized_=false;
};
}
