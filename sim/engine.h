#pragma once
#include "room.h"
#include "Vmachine.h"
#include <vector>

struct Engine {
    // Schedule audio rising edges on the 50 MHz grid. A coincident edge
    // sees the old source value in both models.
    static constexpr int clocks=834208, warm=398*240*8;
    static constexpr int resetClocks=32;
    static uint64_t audioAt(uint64_t n) { return n*24576/50000; }
    Vmachine m;
    Room room;
    Slots slots{};
    Image image{}, reference{};
    std::vector<int16_t> audio;
    uint64_t elapsed=0, offset=0;
    unsigned writes=0, triggered=0, received=0, eventCycle=0;

    void cycle(bool audioRise) {
        m.clk=0;
        m.clk_audio=0;
        m.eval();
        m.clk=1;
        m.clk_audio=audioRise;
        m.eval();
    }

    void restart(unsigned held=0) {
        m.pad=held;
        // At power-up the raster starts at (0,0). A subsequent reset is
        // requested from vblank. Preserve the audio phase in both cases.
        int duration=elapsed ? clocks : warm;
        offset=audioAt(elapsed+resetClocks)+4;
#ifdef FAST
        elapsed+=duration;
        m.reset=1;
        m.tick=0;
        m.pending=0;
        cycle(true);
        m.reset=0;
        cycle(false);
#else
        m.double_request=0;
        for (int i=0; i<duration; ++i) {
            m.async_reset=i<resetClocks;
            cycle(audioAt(elapsed+1)!=audioAt(elapsed));
            ++elapsed;
        }
        require(m.tick,"vblank alignment");
#endif
    }

    void observe(unsigned i) {
        if (m.wr) {
            require(i<4000 && writes<64 && writes==m.addr, "descriptor deadline or order");
            slots[writes++]=m.data;
        }
        if (m.sound) {
            require(triggered==0,"multiple sound writes");
            triggered=m.sound;
            eventCycle=i;
        }
    }

    void sample(unsigned event) {
        require(!(received&event),"duplicate event");
        received |= event;
        audio.push_back(int16_t(m.left));
        audio.push_back(int16_t(m.right));
    }

    void step(unsigned pad, bool twice=false) {
        m.pad=pad;
        writes=triggered=received=eventCycle=0;
        audio.clear();
#ifdef FAST
        (void)twice;
        m.pending=0;
        for (unsigned i=1; i<=4000 && writes<64; ++i) {
            m.tick=(i==1);
            cycle(false);
            observe(i);
        }
        m.tick=0;
        cycle(false);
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
        room.draw(image,slots,m.frame);
#else
        m.double_request=twice;
        int pixels=0;
        auto counter=(elapsed*24576)%50000;
        for (unsigned i=1; i<=clocks; ++i) {
            counter+=24576;
            const bool rising=counter>=50000;
            if (rising) counter-=50000;
            cycle(rising);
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
