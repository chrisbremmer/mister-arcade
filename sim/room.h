#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>

inline void require(bool good, const std::string &msg) {
    if (!good) throw std::runtime_error(msg);
}

using Image = std::array<uint32_t, 320*240>;
using Slots = std::array<uint64_t, 64>;

// Independent display model for interactive play and a pixel oracle for RTL.
class Room {
    std::array<unsigned,1200> map;
    std::array<unsigned,256> palette;
    std::array<unsigned,16384> tiles;
    std::array<unsigned,65536> sprites;
    template<class Table> static void load(Table &table, const char *name, unsigned limit) {
        std::ifstream input(name);
        input >> std::hex;
        for (auto &v : table) {
            input >> v;
            require(bool(input) && v<limit, std::string("invalid ROM ") + name);
        }
        std::string extra;
        require(!(input>>extra), "oversized ROM");
    }

public:
    Room() {
        // Verilator only warns if $readmemh cannot open the collision map.
        // Fail closed even when launching a binary outside the Make targets.
        std::array<unsigned,1200> solid;
        load(solid,"solid.hex",2);
        load(map,"map.hex",32768);
        load(palette,"palette.hex",1<<24);
        load(tiles,"tiles.hex",16);
        load(sprites,"sprites.hex",16);
    }

    void draw(Image &out, const Slots &slots, unsigned frame) const {
        for (int y=0; y<240; ++y) {
            std::array<int,320> row{};
            int count = 0;
            for (auto d : slots) {
                if (!(d & (1ULL<<34))) continue;
                int top=int(((d>>10)&511)^256)-256, left=int((d&1023)^512)-512;
                if (y<top || y>=top+16 || left<=-16 || left>=320) continue;
                require(++count<=16,"sprite row overflow");
                int sy=(y-top)^((d>>32)&1 ? 15 : 0);
                int base=((d>>19)&255)*256 + sy*16;
                for (int x=std::max(0,left); x<std::min(320,left+16); ++x) {
                    int ink=sprites[base+((x-left)^((d>>31)&1 ? 15 : 0))];
                    if (ink && !row[x]) row[x]=ink+16*((d>>27)&15)+256*((d>>33)&1);
                }
            }
            for (int x=0; x<320; ++x) {
                unsigned t=map[y/8*40+x/8];
                int u=(x&7)^(t&4096 ? 7 : 0), v=(y&7)^(t&8192 ? 7 : 0);
                unsigned ink=tiles[(t&255)*64+v*8+u];
                unsigned bank=(t>>8)&15;
                if (bank<8 && ink>=12) ink=12+((ink+frame/8)&3);
                auto fg=row[x];
                auto index=fg && (fg>=256 || !(t&16384) || !ink) ? fg&255 : bank*16+ink;
                out[y*320+x]=palette[index];
            }
        }
    }
};
