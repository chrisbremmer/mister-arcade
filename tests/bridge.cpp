// Drive the pinned MiSTer file-transfer state machine via HPS_BUS.
// This supplies bus transactions, not a Linux process or physical HPS.
#include "Vbridge.h"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <vector>

namespace {
Vbridge m;
uint64_t now;
using Bytes=std::vector<uint8_t>;
#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr,"bridge.cpp:%d failed %s at %llu fault %u address %u\n", \
        __LINE__,#expr,(unsigned long long)now,m.fault,m.address); \
    std::exit(1); \
} } while (0)

void clocks(unsigned n=1) {
    while (n--) {
        m.clk=0;
        m.audio=0;
        m.eval();
        m.clk=1;
        m.audio=((now+1)*24576/50000 != now*24576/50000);
        m.eval();
        ++now;
        CHECK(!m.wide && !m.wait_io);
    }
}

void word(unsigned v) {
    m.value=v;
    m.strobe=1;
    clocks();
    m.strobe=0;
    clocks();
}

void deselect() {
    m.file_select=m.io_select=0;
    clocks(4);
}

void command(bool file, unsigned op, unsigned v) {
    m.file_select=file;
    m.io_select=!file;
    word(op);
    word(v);
    deselect();
}

Bytes image(const char *name) {
    std::ifstream f(name,std::ios::binary);
    Bytes bytes{std::istreambuf_iterator<char>(f),{}};
    CHECK(!f.bad() && bytes.size()>=36 && bytes.size()<=49184);
    return bytes;
}

void transfer(unsigned index,const Bytes &bytes) {
    command(true,0x55,index);
    command(true,0x53,1);
    CHECK(m.downloading==(index==1));
    for (size_t i=0;i<bytes.size();++i) {
        if (i%512==0) {
            if (i) deselect();
            m.file_select=1;
            word(0x54);
        }
        word(bytes[i]);
        CHECK(m.write_byte && m.address==i && m.byte_out==bytes[i]);
        clocks(1+i%3);
        CHECK(!m.write_byte);
    }
    deselect();
    command(true,0x53,0);
    CHECK(!m.downloading);
}

void expect_input(unsigned pad, unsigned x, unsigned hero=0) {
    command(false,0x02,pad); // Joystick 0
    CHECK(m.pad==pad);
    for (unsigned n=0;n<1000000 && !m.committed;++n) clocks();
    CHECK(m.armed && m.loaded && m.committed && m.x==x && !m.fault && !m.indicator);
    if (hero) {
        // Both builds move at the same speed. Check the four parts of
        // their actual idle pose in the descriptor stream to tell them apart.
        unsigned quadrants = 0;
        for (unsigned i=0; i<64; ++i) {
            CHECK(m.sprite_write);
            unsigned image_id = (m.sprite_data >> 19) & 255;
            if ((m.sprite_data & (1ULL<<34)) && image_id >= hero && image_id < hero+4)
                quadrants |= 1u << (image_id-hero);
            clocks();
        }
        CHECK(quadrants == 15);
    }
    command(false,0x02,0);
}
}

int main(int argc, char **argv) {
    CHECK(argc==1 || (argc==2 && !std::strcmp(argv[1],"trial")));
    m.reset=1;
    clocks(32);
    m.reset=0;
    deselect();
    Bytes room=image("ember-vault.evf");
    transfer(2,room);
    CHECK(!m.loaded && !m.fault);
    transfer(1,room);
    expect_input(1,161);
    command(false,0x1e,1); // OSD soft reset retains verified code.
    clocks(32);
    CHECK(m.loaded && !m.armed);
    command(false,0x1e,0);
    expect_input(1,161);
    transfer(1,image("vault-test.evf"));
    expect_input(1,162);
    if (argc == 2) {
        // Load the larger arena through the real file-transfer state
        // machine, select Bellbreaker, dash, then reset back to selection.
        transfer(1,image("trial.evf"));
        expect_input(0,160,84);
        expect_input(1,160,120);
        expect_input(16,160,120);
        expect_input(1 | 32,166);
        command(false,0x1e,1);
        clocks(32);
        CHECK(m.loaded && !m.armed);
        command(false,0x1e,0);
        expect_input(0,160,84);
        // Right must switch builds again. In combat it would move x.
        expect_input(1,160,120);
        transfer(1,room);
        expect_input(1,161);
        std::puts("HPS bus model: trial menu, start, dash, reset and return to training OK");
    }
    room.pop_back();
    transfer(1,room);
    clocks(64);
    CHECK(!m.loaded && m.fault==1 && m.indicator);
    transfer(1,image("ember-vault.evf"));
    expect_input(1,161);
    std::puts("HPS bus model: index, byte stream, chunks, joystick, OSD reset, swap and recovery OK");
}
