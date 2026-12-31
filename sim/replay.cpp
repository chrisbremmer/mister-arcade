#include "engine.h"
#include <chrono>
#include <iomanip>
#include <iostream>

namespace {
struct Trace {
    uint64_t h=14695981039346656037ULL;
    void add(uint64_t v, int bytes) {
        for (int i=0; i<bytes; ++i) {
            h=(h^(v&255))*1099511628211ULL;
            v>>=8;
        }
    }
};

void capture(const Engine &e, std::ofstream &pixels, std::ofstream &sound) {
    std::array<char,320*240*3> buf;
    int i=0;
    for (auto rgb : e.image) {
        buf[i++]=char(rgb>>16); buf[i++]=char(rgb>>8); buf[i++]=char(rgb);
    }
    pixels.write(buf.data(),buf.size());
    for (auto v : e.audio) {
        sound.put(char(v)); sound.put(char(uint16_t(v)>>8));
    }
    require(bool(pixels) && bool(sound),"capture write failed");
}

void replay(int count, std::istream &inputs, bool save) {
    Engine e;
    std::ofstream pixels, sound;
    if (save) {
        pixels.open("video.rgb",std::ios::binary);
        sound.open("sound.pcm",std::ios::binary);
    }
    std::ofstream timing("events.txt");
    e.restart();
    unsigned heard=0, broken=0, frames=0;
    auto begin=std::chrono::steady_clock::now();
    for (int i=0; i<count; ++i) {
        unsigned pad;
        require(bool(inputs>>pad) && pad<=255,"invalid controller trace");
        // Switch in both directions while the animation is active.
        if (count==8 && i==3) e.restart();
        e.step(pad,i%600>=180 && i%600<300);
        if (count==8 && i==3)
            require(e.state().px==160 && e.state().py==162 && !e.state().action && !e.received,
                    "hot reset while dashing");
        auto &m=e.state();
        Trace video, audio, state;
        for (auto rgb:e.image) video.add(rgb,3);
        for (auto value:e.audio) audio.add(uint16_t(value),2);
        for (auto word:e.slots) state.add(word,5);
        for (unsigned v: {unsigned(m.px),unsigned(m.py),unsigned(m.frame),unsigned(m.action),
                          unsigned(m.cooldown),unsigned(m.paused),unsigned(m.diagnostic),
                          unsigned(m.alive),e.received}) state.add(v,2);
        if (e.received) timing<<i<<" "<<e.received<<" "<<e.eventSample<<"\n";
        heard |= e.received;
        broken |= (m.alive^7);
        frames+=e.audio.size()/2;
        std::cout<<std::dec<<i<<" "<<pad<<" "<<m.px<<" "<<int(m.py)<<" "<<int(m.alive)
                 <<" "<<e.received<<" "<<std::hex<<state.h<<" "<<video.h<<" "<<audio.h<<"\n";
        if (save) capture(e,pixels,sound);
        if ((i+1)%60==0) std::cout.flush();
    }
    timing.close();
    require(bool(timing),"event log");
    if (save) {
        sound.close(); pixels.close();
        require(bool(sound)&&bool(pixels),"capture close failed");
    }
#ifdef CPU_GAME
    std::cerr<<"Peak submission "<<e.peak<<" clocks\n";
#endif
    double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count();
    std::cerr<<count<<" frames, "<<frames<<" stereo samples, events "<<heard
             <<", broken mask "<<broken<<", "<<seconds<<" s, "<<count/seconds<<" fps\n";
    if (count==8) require(heard==10,"dash or strike missing");
#ifdef ARENA
    if (count>=600) require(heard==63,"missing combat sounds");
#else
    if (count>=600) require(heard==63 && broken==7,"route missed interactions");
#endif
}
}
int main(int argc, char **argv) try {
    require(argc==3 || argc==4,"usage: replay count pad-file [capture]");
    std::ifstream inputs(argv[2]);
    int count=std::stoi(argv[1]);
    require(count>0 && count<=12000,"frame count out of bounds");
    replay(count,inputs,argc==4);
    return 0;
} catch (const std::exception &exc) {
    std::cerr<<exc.what()<<"\n";
    return 1;
}
