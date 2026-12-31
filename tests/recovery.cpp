// Keep the real scanout running through loading, bad code and recovery.
#include "../sim/engine.h"
#include <iostream>
#include <iterator>

namespace {
Engine core;
using ImageBytes=std::vector<uint8_t>;
ImageBytes readImage(const char *name) {
    std::ifstream f(name,std::ios::binary);
    ImageBytes bytes{std::istreambuf_iterator<char>(f),{}};
    require(!f.bad() && bytes.size()>=36 && bytes.size()<=49184,"missing EVF");
    return bytes;
}

struct Scan {
    Image pixels{};
    int commits=0, writes=0, events=0;
};

// Always start at logical row 0. Drive downloads during active video.
Scan scan(unsigned pad, const ImageBytes &bytes={}, bool reset=false) {
    auto &m=core.m;
    Scan out;
    m.pad=pad;
    constexpr unsigned start=80000;
    const unsigned end=start+unsigned(bytes.size());
    for (unsigned i=0;i<Engine::clocks;++i) {
        m.async_reset=reset && i<32;
        m.downloading=!bytes.empty() && i>=start-1 && i<end;
        m.ld_wr=m.downloading && i>=start;
        if (m.ld_wr) {
            m.ld_addr=i-start;
            m.ld_data=bytes[m.ld_addr];
        }
        auto n=core.elapsed++;
        bool rise=Engine::audioAt(n+1)!=Engine::audioAt(n);
        core.cycle(rise);
        if (m.ce!=(i%8==7) || m.tick!=(i+1==Engine::warm) || m.missed || m.late)
            throw std::runtime_error("raster timing changed");
        if (m.ce) {
            unsigned x=i/8%398, y=i/8/398;
            if (m.hs!=(x>=330 && x<360) || m.vs!=(y>=245 && y<248) ||
                m.de!=(x<320 && y<240)) throw std::runtime_error("sync changed");
            if (m.de) out.pixels[320*y+x]=m.rgb;
        }
        if (m.downloading && i>=start+32 && (m.rgb || m.left || m.right))
            throw std::runtime_error("output during loading");
        out.commits+=m.committed;
        out.writes+=m.wr;
        if (rise && m.sample) out.events|=m.fired;
    }
    return out;
}
}

int main() try {
    auto fault=readImage("fault.evf");
    auto invalid=fault;
    invalid.back()^=1;
    scan(0,{},true);
    require(!core.m.loaded,"booted without firmware");
    auto good=scan(0,fault);
    require(good.commits==1 && good.writes==64 && good.events==63,"fixture");
    auto miss=scan(11);
    require(core.m.fault==5 && !miss.commits && !miss.writes && !miss.events,"deadline");
    auto frozen=scan(0);
    require(miss.pixels!=Image{} && miss.pixels==frozen.pixels &&
            !frozen.writes && !frozen.events,"failed to hold last picture");
    auto trap=scan(10,{},true);
    require(core.m.fault==2 && trap.commits==1 && trap.writes==64,"trap during drain");
    scan(0,invalid);
    auto blank=scan(0);
    require(core.m.fault==1 && !core.m.loaded && !blank.commits &&
            blank.pixels==Image{} && !core.m.left && !core.m.right,"bad image");
    auto game=scan(1,readImage("ember-vault.evf"));
    require(!core.m.fault && game.commits==1 && core.m.px==161,"recovery");
    require(scan(0).pixels!=Image{},"black after recovery");
    std::cout<<"Core sync, held picture, mute, trap and live recovery OK\n";
    return 0;
} catch (const std::exception &e) {
    std::cerr<<"Recovery failed: "<<e.what()<<"\n";
    return 1;
}
