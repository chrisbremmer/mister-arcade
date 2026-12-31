// Run in a fresh scratch directory. The fixtures never touch the game's art.
#include "Vvault_video.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {
template<class Pattern> void fixture(const char *name, int size, Pattern pattern) {
    FILE *file = std::fopen(name, "wx");
    if (!file) {
        std::perror(name);
        std::exit(1);
    }
    for (int i = 0; i < size; ++i)
        std::fprintf(file, "%x\n", unsigned(pattern(i)));
    if (std::fclose(file)) std::exit(1);
}

int tile(int id, int u, int v) { return (id + (id >> 4) + u + 3*v) % 16; }
int ink(int id, int u, int v) { return (id + (id >> 4) + 3*u + 5*v) % 16; }
unsigned palette(int idx) { return 0x010101u * idx; }

struct Sprite {
    int x, y, id, bank;
    bool flip_x, flip_y, above, enabled;
    unsigned long long word() const {
        return (x & 1023u) | ((y & 511u) << 10) | (id << 19) | (bank << 27)
             | (flip_x * (1ull << 31)) | (flip_y * (1ull << 32))
             | (above * (1ull << 33)) | (enabled * (1ull << 34));
    }
};

using Table = std::array<Sprite,64>;

std::vector<Sprite> intersecting(const Table &objects, int y) {
    std::vector<Sprite> list;
    for (const auto &s : objects)
        if (s.enabled && s.x > -16 && s.x < 320 && y >= s.y && y < s.y + 16)
            list.push_back(s);
    return list;
}

// Independent geometric reference. The tile number and attributes follow
// the fixture's coordinates, avoiding any dependence on the RTL pipeline.
unsigned reference(int x, int y, int frame, const std::vector<Sprite> &row) {
    int i = (y / 8) * 40 + x / 8;
    int bank = i % 16;
    int u = (i & 1) ? 7 - x%8 : x%8;
    int v = (i & 2) ? 7 - y%8 : y%8;
    int bg = tile(i%256, u, v);
    if (bank < 8 && bg >= 12) bg = 12 + (bg - 12 + frame/8) % 4;
    int idx = bank*16 + bg;
    for (unsigned j = 0; j < row.size() && j < 16; ++j) {
        const auto &s = row[j];
        if (x < s.x || x >= s.x + 16) continue;
        int sx = x - s.x;
        int sy = y - s.y;
        int pixel = ink(s.id, s.flip_x ? 15 - sx : sx, s.flip_y ? 15 - sy : sy);
        if (!pixel) continue;
        if (s.above || !(i & 4) || !bg) idx = s.bank*16 + pixel;
        break;
    }
    return idx == 0x11 ? 0x34bc89u : palette(idx);
}

void cycle(Vvault_video &d) {
    d.clk = 0; d.eval();
    d.clk = 1; d.eval();
}

void run(Vvault_video &d, const Table &objects, bool doubled, int frame) {
    d.reset = 1;
    d.x = 0; d.y = 240; d.phase = 0;
    d.doubled = doubled;
    d.frame = frame;
    cycle(d);
    d.reset = 0;
    d.pal_wr = 1;
    d.pal_addr = 0x11;
    d.pal_data = 0x34bc89;
    cycle(d);
    d.pal_wr = 0;
    d.wr = 1;
    for (unsigned i = 0; i < objects.size(); ++i) {
        d.addr = i;
        d.data = objects[i].word();
        cycle(d);
    }
    d.wr = 0;
    int pulses = 0;
    for (int y = -1; y < 240; ++y) {
        d.y = y < 0 ? 261 : y;
        auto row = intersecting(objects,y);
        const int next = y == 239 ? 0 : int(intersecting(objects,y+1).size());
        int over = 0;
        for (int copy = 0; copy <= int(doubled); ++copy) {
            for (int x = 0; x < 398; ++x) {
                d.x = x;
                for (int p = 0; p < (doubled ? 4 : 8); ++p) {
                    d.phase = p;
                    d.clk = 0;
                    d.eval();
                    if (p == (doubled ? 3 : 7)) {
                        unsigned ref = (x < 320 && y >= 0) ? reference(x,y,frame,row) : 0;
                        if (d.rgb != ref) {
                            std::fprintf(stderr,"mode %d row %d copy %d x %d: got %06x expected %06x\n",
                                         int(doubled),y,copy,x,d.rgb,ref);
                            std::exit(1);
                        }
                    }
                    d.clk = 1;
                    d.eval();
                    if (d.late) {
                        std::fprintf(stderr,"missed row deadline at %d\n",y);
                        std::exit(1);
                    }
                    over += d.overflow;
                }
            }
        }
        if (over != int(next > 16)) {
            std::fprintf(stderr,"overflow pulses at y=%d were %d with %d eligible\n",y,over,next);
            std::exit(1);
        }
        pulses += over;
    }
    std::printf("video %s frame=%d, all pixels match, overflow=%d, late=0\n",
                doubled ? "2x" : "1x",frame,pulses);
}
}

int main() {
    fixture("sprites.hex",65536,[](int i) { return ink(i/256,i%16,i/16%16); });
    fixture("tiles.hex",16384,[](int i) { return tile(i/64,i%8,i/8%8); });
    fixture("map.hex",1200,[](int i) { return (i%256) | ((i%16)<<8) | ((i%8)<<12); });
    fixture("palette.hex",256,palette);

    Vvault_video d;
    Table objects{};
    // 16 visible across the same line. Disabled, fully clipped and
    // nonintersecting sprites must not displace the last visible slot.
    objects[0] = {-16,0,17,1,false,false,true,true};
    objects[1] = {320,0,17,1,false,false,true,true};
    objects[2] = {100,0,17,1,false,false,true,false};
    objects[3] = {0,-256,17,1,false,false,true,true};
    for (int i = 0; i < 16; ++i)
        objects[i+4] = {i*16,0,255-i,15-i,bool(i&1),bool(i&2),bool(i&4),true};
    objects[20] = {-15,20,8,13,false,true,true,true};
    objects[21] = {319,21,9,14,true,true,true,true};
    objects[22] = {110,33,3,9,true,false,false,true};
    objects[23] = {114,33,1,8,false,true,true,true};
    objects[24] = {112,36,2,12,false,false,false,true};
    objects[25] = {3,239,7,10,true,false,true,true};
    objects[63] = {300,225,5,11,false,true,true,true};
    for (bool doubled : {false,true}) {
        run(d,objects,doubled,0);
        Table crowded = objects;
        for (int i = 0; i < 64; ++i)
            crowded[i] = {(i%20)*16,77,i,8+i%8,bool(i&1),bool(i&2),true,true};
        run(d,crowded,doubled,8);
        crowded = objects;
        crowded[3] = {308,-12,7,8,true,true,true,true};
        run(d,crowded,doubled,24);
    }
    // A reset released partway through a pixel must not show stale data.
    d.x = 3; d.y = 0; d.phase = 1; d.reset = 1;
    cycle(d);
    d.reset = 0; d.phase = 2;
    cycle(d);
    d.phase = 3; d.clk = 0; d.eval();
    if (d.rgb || d.overflow || d.late) return 1;
    // An artificially shortened scanline must trip the deadline flag.
    d.x = 0; d.phase = 0;
    cycle(d);
    d.y = 1;
    cycle(d);
    if (!d.late) return 1;
    d.final();
}
