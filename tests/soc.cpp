// Exercise the CPU and loader through their external pins. Supply a tick
// and advance through vertical blank, skipping the idle active-display time.
#include "Vvault_soc.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include <zlib.h>

namespace {
using Bytes = std::vector<uint8_t>;
enum Fault { OK, IMAGE, TRAP, BUS, PROTOCOL, DEADLINE, BOOT };
constexpr unsigned deadline = 60000;
Vvault_soc soc;
unsigned peak;

#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr, "soc.cpp:%d failed %s (fault=%u loaded=%u armed=%u cycles=%u)\n", \
                 __LINE__, #expr, soc.fault, unsigned(soc.loaded), unsigned(soc.armed), soc.cycles); \
    std::exit(1); \
} } while (0)

void run(unsigned clocks = 1) {
    for (unsigned i = 0; i < clocks; ++i) {
        soc.clk = 0;
        soc.eval();
        soc.clk = 1;
        soc.eval();
    }
}

void reset() {
    soc.reset = 1;
    run(4);
    soc.reset = 0;
    run();
    CHECK(!soc.armed && !soc.wr && !soc.sound);
}

Bytes read_image(const char *name) {
    std::string path = std::string("build/firmware/") + name + ".evf";
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        std::fprintf(stderr, "Cannot open %s\n", path.c_str());
        std::exit(1);
    }
    Bytes image{std::istreambuf_iterator<char>(in), {}};
    CHECK(!in.bad() && image.size() >= 36);
    return image;
}

void put(Bytes &bytes, size_t pos, uint32_t value) {
    for (int i = 0; i < 4; ++i) bytes.at(pos+i) = uint8_t(value >> (i*8));
}

void checksum(Bytes &bytes) {
    auto crc = crc32(0, bytes.data(), 28);
    put(bytes, 28, crc32(crc, bytes.data()+32, unsigned(bytes.size()-32)));
}

// Tiny RV32IM programs for faults that C cannot express portably.
Bytes program(const std::vector<uint32_t> &words) {
    Bytes image(32 + 4*words.size());
    put(image, 0, 0x31465645);
    put(image, 4, 1);
    put(image, 8, uint32_t(4*words.size()));
    put(image, 12, 16384);
    for (size_t i = 0; i < words.size(); ++i) put(image, 32+4*i, words[i]);
    checksum(image);
    return image;
}

void download(const Bytes &bytes, unsigned gap = 0, int skip = -1, int interrupt = -1) {
    soc.downloading = 1;
    run(gap);
    for (int i = 0; i < int(bytes.size()); ++i) {
        soc.ld_addr = i + (i == skip);
        soc.ld_data = bytes[i];
        soc.ld_wr = 1;
        soc.reset = i == interrupt;
        run();
        CHECK(!soc.loaded && !soc.armed && !soc.wr && !soc.sound);
        soc.reset = 0;
        soc.ld_wr = 0;
        run(gap);
    }
    soc.downloading = 0;
    run(2);
}

void boot() {
    CHECK(soc.loaded && !soc.fault);
    for (unsigned i = 0; i < 100000 && !soc.armed && !soc.fault; ++i) run();
    CHECK(soc.armed && !soc.fault);
}

void reject(const Bytes &bytes, unsigned gap = 1, int skip = -1, int interrupt = -1) {
    download(bytes, gap, skip, interrupt);
    CHECK(!soc.loaded && soc.fault == IMAGE);
    reset();
    run(5000);
    CHECK(!soc.loaded && !soc.armed && !soc.wr);
}

void loader(const Bytes &check) {
    reject({});
    reject(Bytes(check.begin(), check.begin()+31));
    reject(Bytes(check.begin(), check.end()-1));
    auto extra = check;
    extra.push_back(0);
    reject(extra);
    reject(check, 0, 33);
    reject(check, 1, -1, 17);
    reject(check, 0, -1, int(check.size()-1));
    for (int pos : {0, 4, 8, 12, 20, 24, 28, 32}) {
        auto bytes = check;
        bytes[pos] ^= 1;
        if (pos < 28) checksum(bytes); // Isolate semantic header checks.
        reject(bytes);
    }
    reject(program({}));
    reject(program(std::vector<uint32_t>(12289)));
    for (int count : {1, 12288}) {
        download(program(std::vector<uint32_t>(count)));
        CHECK(soc.loaded && !soc.fault);
        run(6000);
        CHECK(soc.fault == TRAP); // Accepted size, illegal instruction.
    }
}

void cpu_faults() {
    auto expect = [](std::vector<uint32_t> words, Fault fault) {
        download(program(words));
        CHECK(soc.loaded && !soc.fault);
        run(fault == BOOT ? 1100000 : 7000);
        CHECK(soc.fault == unsigned(fault) && !soc.wr && !soc.sound);
    };
    constexpr uint32_t base = 0x10000537, one = 0x00100593, arm = 0x00b52e23;
    constexpr uint32_t loop = 0x0000006f;
    expect({loop}, BOOT);
    expect({0x00002023}, BUS);             // sw zero,0(zero) into program memory
    expect({0x00402403}, BUS);             // lw s0,4(zero) beyond image
    expect({0x00000013}, TRAP);            // nop falls off end
    expect({0x00010537, 0x00050067}, TRAP);  // jump into working RAM
    expect({base, one, 0x00b52ea3, loop}, TRAP); // misaligned sw into ARM
    CHECK(!soc.armed);
    expect({base, one, 0x00b50e23, loop}, BUS);  // byte store into ARM
    expect({base, one, arm, arm, loop}, PROTOCOL);
    download(program({base, one, arm, loop})); // Hang immediately after ARM.
    boot();
    soc.tick = 1;
    run();
    soc.tick = 0;
    run(deadline - 1);
    CHECK(!soc.fault);
    run();
    CHECK(soc.fault == DEADLINE && !soc.wr && !soc.sound);
}

void begin_frame(unsigned pad) {
    soc.overflow_bcd = 0x899;
    soc.pad = pad;
    soc.tick = 1;
    run();
    soc.pad = 0;
    soc.overflow_bcd = 0;
    soc.tick = 0;
    CHECK(!soc.wr && !soc.sound && !soc.committed);
    for (unsigned i = 1; i < deadline; ++i) {
        run();
        CHECK(!soc.wr && !soc.sound && !soc.committed);
    }
}

using Slots = std::array<uint64_t, 64>;

Slots submit(unsigned pad, unsigned sound, bool trap_during_drain = false) {
    begin_frame(pad);
    CHECK(!soc.fault && soc.cycles > 0 && soc.cycles < 45000);
    peak = std::max(peak, unsigned(soc.cycles));
    Slots slots{};
    for (unsigned i = 0; i < slots.size(); ++i) {
        run();
        CHECK(soc.wr && soc.addr == i && soc.committed == (i == 0));
        CHECK(soc.sound == (i == 0 ? sound : 0));
        slots[i] = soc.data;
    }
    CHECK(soc.fault == (trap_during_drain ? TRAP : OK));
    run();
    CHECK(!soc.wr && !soc.sound && !soc.committed);
    return slots;
}

void diagnostic(const Bytes &check) {
    auto verify = [](unsigned id) {
        CHECK(submit(0xa5 + id, 0) == Slots{});
        CHECK(soc.frame == id && soc.debug0 == 0x50415353 && soc.debug1 == 0xa5 + id);
    };
    for (int gap : {0, 1, 3}) {
        download(check, gap);
        boot();
        verify(1);
        verify(2);
        reset(); // Retain verified program, clear CPU and game state.
        boot();
        verify(1);
    }
}

void protocol(const Bytes &image) {
    download(image);
    for (unsigned test = 1; test <= 9; ++test) {
        reset();
        boot();
        begin_frame(test);
        CHECK(soc.fault == PROTOCOL);
        for (int i = 0; i < 66; ++i) {
            run();
            CHECK(!soc.wr && !soc.committed && !soc.sound && !soc.frame);
        }
    }
    for (unsigned test : {0u, 10u}) {
        reset();
        boot();
        auto slots = submit(test, 63, test == 10);
        CHECK(soc.frame == 7 && soc.debug0 == 7 && soc.debug1 == 0x899);
        for (unsigned i = 0; i < 64; ++i)
            CHECK(slots[i] == 0x7e001234ull + i + ((i%8ull) << 32));
        if (test == 0) {
            begin_frame(11);
            CHECK(!soc.fault);
            run();
            CHECK(soc.fault == DEADLINE);
            for (int i = 0; i < 66; ++i) {
                CHECK(!soc.wr && !soc.sound && !soc.committed);
                CHECK(soc.frame == 7 && soc.debug1 == 0x899);
                run();
            }
        }
    }
}

void swap(const Bytes &image, unsigned x, unsigned speed) {
    download(image);
    boot();
    constexpr unsigned right = 1, dash = 32;
    auto slots = submit(right, 0);
    CHECK((soc.debug0 & 511) == x && (slots[8] & 1023) == x-16 && soc.frame == 1);
    for (int remaining = 6; remaining; --remaining) {
        slots = submit(remaining == 6 ? right | dash : 0, remaining == 6 ? 8 : 0);
        x += speed;
        CHECK((soc.debug0 & 511) == x && (slots[8] & 1023) == x-16);
        CHECK(soc.debug1 == unsigned(remaining << 5));
    }
    submit(0, 0);
    CHECK(!soc.debug1 && (soc.debug0 & 511) == x);
}
}

int main() {
    reset();
    CHECK(!soc.loaded && !soc.fault);
    auto check = read_image("check");
    loader(check);
    cpu_faults();
    diagnostic(check);
    protocol(read_image("fault"));
    // One continuously clocked instance. No external reset between images.
    auto room = read_image("ember-vault");
    swap(room, 161, 6);
    swap(read_image("vault-test"), 162, 5);
    swap(room, 161, 6);
    std::printf("RV32IM boot, loader, fault, deadline and live image swap OK, peak %u clocks\n", peak);
}
