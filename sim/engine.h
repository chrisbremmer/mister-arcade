#pragma once
#include "room.h"
#include "Vmachine.h"
#include <vector>
#ifdef HOST_GAME
#include "../firmware/game.h"
#endif

struct Engine {
    // Schedule audio rising edges on the 50 MHz grid. A coincident edge
    // sees the old source value in both models.
    static constexpr int clocks=834208, warm=398*240*8;
    static constexpr int resetClocks=32;
    static uint64_t audioAt(uint64_t n) { return n*24576/50000; }
    Vmachine m;
#ifdef HOST_GAME
    struct View { unsigned px,py,cooldown,paused,diagnostic,alive,frame,action; } view{};
    const View &state() const { return view; }
#else
    const Vmachine &state() const { return m; }
#endif
#ifdef CPU_GAME
    unsigned peak=0;
    // End the first load exactly 60 audio samples after M1's reset.
    static constexpr int loadedAt=resetClocks+62500;
#endif
    Room room;
    Slots slots{};
    Image image{}, reference{};
    std::vector<int16_t> audio;
    uint64_t elapsed=0, offset=0;
    unsigned writes=0, triggered=0, received=0, eventCycle=0, eventSample=0;

    void cycle(bool audioRise) {
        m.clk=0;
#ifndef HOST_GAME
        m.clk_audio=0;
#endif
        m.eval();
#ifdef HOST_GAME
        m.clk=audioRise;
#else
        m.clk=1;
        m.clk_audio=audioRise;
#endif
        m.eval();
    }

    void restart(unsigned held=0) {
#ifdef HOST_GAME
        game_init(held);
        m.strobe=1;
#else
        m.pad=held;
#endif
        // At power-up the raster starts at (0,0). A subsequent reset is
        // requested from vblank. Preserve the audio phase in both cases.
        int duration=elapsed ? clocks : warm;
        offset=audioAt(elapsed+resetClocks)+4;
#ifdef FAST
        elapsed+=duration;
        m.reset=1;
#ifndef HOST_GAME
        m.tick=0;
#endif
        m.pending=0;
        cycle(true);
        m.reset=0;
        cycle(false);
#else
#ifdef CPU_GAME
        std::vector<unsigned char> imageBytes;
        const bool cold=!elapsed;
        if (cold) {
            std::ifstream evf("ember-vault.evf",std::ios::binary|std::ios::ate);
            auto size=evf.tellg();
            require(size>=36 && size<=49184,"missing or invalid firmware length");
            imageBytes.resize(size);
            evf.seekg(0);
            require(bool(evf.read(reinterpret_cast<char*>(imageBytes.data()),size)),"EVF read");
        }
        const int first=loadedAt-1-int(imageBytes.size());
#endif
        m.double_request=0;
        for (int i=0; i<duration; ++i) {
            m.async_reset=i<resetClocks;
#ifdef CPU_GAME
            m.downloading=cold && i>=first-1 && i<loadedAt-1;
            m.ld_wr=m.downloading && i>=first;
            if (m.ld_wr) {
                m.ld_addr=i-first;
                m.ld_data=imageBytes[i-first];
            }
#endif
            cycle(audioAt(elapsed+1)!=audioAt(elapsed));
            ++elapsed;
        }
        require(m.tick,"vblank alignment");
#ifdef CPU_GAME
        require(m.loaded && m.armed && !m.fault,"boot fault "+std::to_string(m.fault));
#endif
#endif
    }

#ifndef HOST_GAME
    void observe(unsigned i) {
        if (m.wr) {
#ifdef CPU_GAME
            require(i==60001+writes,"descriptor publication clock");
#else
            require(i<4000,"descriptor deadline");
#endif
            require(writes<64 && writes==m.addr,"descriptor order");
            slots[writes++]=m.data;
        }
        if (m.sound) {
            require(triggered==0,"multiple sound writes");
            triggered=m.sound;
            eventCycle=i;
        }
    }

#endif
    void sample(unsigned event) {
        require(!(received&event),"duplicate event");
        if (event) eventSample=unsigned(audio.size()/2);
        received |= event;
        audio.push_back(int16_t(m.left));
        audio.push_back(int16_t(m.right));
    }

    void step(unsigned pad, bool twice=false) {
#ifndef HOST_GAME
        m.pad=pad;
#endif
        writes=triggered=received=eventCycle=0;
        audio.clear();
#ifdef FAST
        (void)twice;
        m.pending=0;
#ifdef HOST_GAME
        GameFrame f;
        game_step(pad,0,&f);
        const unsigned d=f.debug0;
        view={d&511,(d>>9)&255,(d>>17)&63,(d>>23)&1,(d>>24)&1,(d>>25)&7,f.frame,f.debug1};
        for (;writes<64;++writes)
            slots[writes]=f.sprites[writes][0] | (uint64_t(f.sprites[writes][1])<<32);
        triggered=f.sound;
        eventCycle=60001;
#else
        for (unsigned i=1; i<=4000 && writes<64; ++i) {
            m.tick=(i==1);
            cycle(false);
            observe(i);
        }
        m.tick=0;
        cycle(false);
#endif
        // The source XORs its toggle one edge after the pulse. Account
        // for the receiver's two synchronizers before the next sample.
        auto ready=audioAt(elapsed+eventCycle+1)+3;
        auto start=audioAt(elapsed)-offset;
        auto end=audioAt(elapsed+clocks)-offset;
        for (auto n=start/512+1; n<=end/512; ++n) {
            m.pending=(!received && n*512+offset>=ready) ? triggered : 0;
            cycle(true);
            sample(m.pending);
        }
        room.draw(image,slots,state().frame);
#else
        m.double_request=twice;
        int pixels=0;
        auto counter=(elapsed*24576)%50000;
        for (unsigned i=1; i<=clocks; ++i) {
            counter+=24576;
            const bool rising=counter>=50000;
            if (rising) counter-=50000;
            cycle(rising);
#ifdef CPU_GAME
            if (m.fault) throw std::runtime_error("CPU fault "+std::to_string(m.fault));
            if (m.committed!=(i==60001) || (m.sound && !m.committed))
                throw std::runtime_error("publication timing");
            if (m.committed) {
                require(m.cycles && m.cycles<60000,"submission deadline");
                peak=std::max(peak,unsigned(m.cycles));
            }
#endif
            if (m.wr || m.sound) observe(i);
            if (m.overflow || m.late || m.missed) throw std::runtime_error("overflow or missed line");
            if (m.tick != (i==clocks)) throw std::runtime_error("frame length");
            if (m.ce && !m.de && m.rgb) throw std::runtime_error("color in blanking");
            if (m.ce && m.de) {
                int x=pixels%320, row=pixels/320;
                int at=row/(twice?2:1)*320+x;
                if (at>=int(image.size())) throw std::runtime_error("too many pixels");
                if (twice && row%2 && image[at]!=m.rgb)
                    throw std::runtime_error("doubled scanlines differ");
                image[at]=m.rgb;
                ++pixels;
            }
            if (rising && m.sample) sample(m.fired);
        }
        require(pixels==320*240*(twice?2:1),"active frame size");
        room.draw(reference,slots,m.frame);
        auto mismatch=std::mismatch(reference.begin(),reference.end(),image.begin());
        if (mismatch.first!=reference.end()) {
            int p=int(mismatch.first-reference.begin());
            throw std::runtime_error("RGB mismatch at "+std::to_string(p%320)+","+std::to_string(p/320));
        }
        auto count=(audioAt(elapsed+clocks)-offset)/512-(audioAt(elapsed)-offset)/512;
        require(audio.size()==2*count,"sample clock");
#endif
        require(writes==64 && triggered==received,"missing descriptor or audio event");
        elapsed+=clocks;
    }
};
