#include "Vbench.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <set>
#include <stdexcept>

static void check(bool ok, const char *msg) { if (!ok) throw std::runtime_error(msg); }
int main() {
    Vbench m;
    auto clock = [&] { m.clk=0; m.eval(); m.clk=1; m.eval(); };
    m.reset=1; m.events=0;
    for (int field=0; field<3; ++field) {
        int copies = field==1 ? 2 : 1;
        int ticks=0;
        for (int i=0; i<834208; ++i) {
            m.double_request = i>50000 ? field==0 : field==1;
            if (i==8000) m.reset=0;
            if (i==12000) m.reset=1;
            int p=i/(8/copies), x=p%398, row=p/398, y=row/copies;
            clock();
            ticks+=m.tick;
            check(m.ce == ((i+1)%(8/copies)==0), "pixel cadence");
            if (m.ce) {
                check(m.de == (x<320 && y<240), "display enable");
                check(m.hs == (x>=330 && x<360), "hsync");
                check(m.vs == (y>=245 && y<248), "vsync");
            }
        }
        check(ticks==1,"frame tick");
    }
    std::set<uint64_t> hashes;
    auto start=std::chrono::steady_clock::now();
    int peak=0;
    for (int effect=0; effect<7; ++effect) {
        m.reset=1; m.events=0; clock();
        check(!m.left && !m.right && !m.fired, "silent reset");
        m.reset=0;
        uint64_t h=14695981039346656037ULL;
        int fires=0, voice_peak=0;
        for (int i=0; i<17000*512; ++i) {
            if (i==511) m.events=effect==6 ? 63 : 1<<effect;
            clock();
            check(m.sample == (i%512==511), "audio cadence");
            if (m.fired) {
                check(m.fired==m.events && i==1023,"toggle crossing");
                ++fires;
            }
            if (m.sample) {
                for (int16_t channel:{int16_t(m.left),int16_t(m.right)}) {
                    voice_peak=std::max(voice_peak,std::abs(int(channel)));
                    h=(h^uint16_t(channel))*1099511628211ULL;
                }
            }
        }
        check(!m.left && !m.right && fires==1,"envelope or trigger");
        check(voice_peak>1000, "quiet effect");
        peak=std::max(peak,voice_peak);
        hashes.insert(h);
    }
    check(hashes.size()==7 && peak>1000 && peak<24576, "effects, peak");
    double elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    std::cout<<"Raster 1x/2x/1x and resets OK, 6 effects + combined, peak "<<peak
             <<", unit benchmark "<<(7*17000*512/elapsed/1e6)<<" MHz\n";
}
