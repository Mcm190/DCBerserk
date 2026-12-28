// Development build only (BK_LINK_GAME): environment variables for finding things in the game's memory.
//   BK_RAM=DIR,FIRST,STEP[,LO,HI]   write RAM [LO,HI) as DIR/<vblank>.ram every STEP vblanks from FIRST
//   BK_POKE=V:ADDR:SIZE:VALUE,...   at vblank V (V+ : from V on) store VALUE (hex) of SIZE bytes at ADDR (hex)
//   BK_TOUR=A-B[:FRAMES[:SEED]]     the level tour (tools/tour.py): scenes A to B, FRAMES vblanks each, then the
//                                   next by the game's own scene change. SEED 0 presses nothing, others mash.
//   BK_TOUR_JUMPS=N                 with it: N jumps to random scenes instead of the next one
//   BK_TOUR_FOLLOW=1                 with it: scenes the game itself went past are not visited again
#include "devtools.h"
#include "scenes.h"

#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <string>
#include <vector>

#include "dream/runtime/host_ext.h"
#include "dream/runtime/memory.h"
#include "dream/runtime/system.h"

namespace {
struct Poke { unsigned long at; bool stay; unsigned addr, size, value; };
struct State {
    std::string dir;
    unsigned long first = 0, step = 0;
    unsigned lo = 0x0C170000, hi = 0x0C3C0000;
    std::vector<Poke> pokes;
    State() {
        if (const char* e = std::getenv("BK_RAM")) {
            std::stringstream ss(e);
            std::string p;
            for (int i = 0; std::getline(ss, p, ','); ++i) {
                if (i == 0) dir = p;
                if (i == 1) first = std::strtoul(p.c_str(), nullptr, 10);
                if (i == 2) step = std::strtoul(p.c_str(), nullptr, 10);
                if (i == 3) lo = static_cast<unsigned>(std::strtoul(p.c_str(), nullptr, 16));
                if (i == 4) hi = static_cast<unsigned>(std::strtoul(p.c_str(), nullptr, 16));
            }
        }
        if (const char* e = std::getenv("BK_POKE")) {
            std::stringstream ss(e);
            for (std::string p; std::getline(ss, p, ',');) {
                Poke k{};
                char* end = nullptr;
                k.at = std::strtoul(p.c_str(), &end, 10);
                if (*end == '+') k.stay = true, ++end;
                if (std::sscanf(end, ":%x:%u:%x", &k.addr, &k.size, &k.value) == 3) pokes.push_back(k);
            }
        }
    }
};

// The level tour. The scene number is in the stage object; the game's main loop sees it change, tears the
// scene down and loads the new one, exactly as it does when a level ends.
struct Tour {
    int next = -1, last = -1, at = -1;
    unsigned frames = 900, seed = 0, rnd = 1;
    unsigned long since = 0;
    bool on = false, asked = false, back = false;
    int health = 0, jumps = std::getenv("BK_TOUR_JUMPS") ? std::atoi(std::getenv("BK_TOUR_JUMPS")) : 0;
    unsigned way_state = 1;
    unsigned way() { return way_state ^= way_state << 13, way_state ^= way_state >> 17, way_state ^= way_state << 5; }
    const bool follow = std::getenv("BK_TOUR_FOLLOW") != nullptr;  // go on from where the game went by itself
    Tour() {
        const char* e = std::getenv("BK_TOUR");
        on = e && std::sscanf(e, "%d-%d:%u:%u", &next, &last, &frames, &seed) >= 2;
        back = last < next;
        way_state = static_cast<unsigned>(next) * 7919u + 1;
        rnd = seed * 2654435761u + 1;
    }
    unsigned random() { return rnd ^= rnd << 13, rnd ^= rnd >> 17, rnd ^= rnd << 5; }
    void vblank(dream::System& sys, unsigned long v) {
        dream::Memory& m = sys.memory;
        // "Continue" sends a playable scene to the cutscene before it (docs/GAME-INTERNALS.md): start exactly here
        if (v == 300)
            for (unsigned i = 0; i < 128; ++i) m.write32(0x0C0A0F90 + 4 * i, i);
        const unsigned g = m.read32(0x0C11DFE8), stage = (g >> 24 & 0x1F) == 0x0C ? m.read32(g + 140) : 0;
        if ((stage >> 24 & 0x1F) != 0x0C) return;
        const int scene = static_cast<int>(m.read32(stage + 672));
        if (scene != at) {
            std::printf("tour: scene %d at %lu%s\n", scene, v, at >= 0 && scene != next ? " (by itself)" : "");
            std::fflush(stdout);
            if (follow && scene > next) next = scene;
            at = scene, since = v, asked = false;
        }
        const unsigned long t = v - since;
        // Guts must outlive the mashing: his health (+112) goes back to the most he has had in this scene.
        if (const unsigned guts = m.read32(g + 3252); seed && (guts >> 24 & 0x1F) == 0x0C && !m.read32(g + 3304)) {
            const int hp = static_cast<int>(m.read32(guts + 112));
            if (t < 60 || hp > health) health = hp;
            else if (hp < health && health < 100000) m.write32(guts + 112, static_cast<unsigned>(health));
        }
        dream::host::dev_buttons = 0;
        if (seed) {  // a new button every 12 vblanks, down for 6; a direction all the time
            static unsigned dir = 0, but = 0;
            static const unsigned dirs[] = {0x10, 0x20, 0x40, 0x80, 0x40, 0x80};
            static const unsigned buts[] = {0x400, 0x200, 0x4, 0x2, 0x400, 0x400, 0x4, 0x2};
            if (v % 48 == 0) dir = dirs[random() % 6];
            if (v % 12 == 0) but = buts[random() % 8];
            if (t > 120) dream::host::dev_buttons = static_cast<std::uint16_t>(dir | (v % 12 < 6 ? but : 0));
        }
        for (unsigned k = 1; k <= 4; ++k)
            if (t == k * frames / 4 - 10) {
                char name[48];
                std::snprintf(name, sizeof name, "scene%03d-%u.ppm", scene, k);
                dream::host::dev_screenshot = name;
            }
        if (asked && t % 600 == 0) {
            dream::host::dev_screenshot = "stuck.ppm";
            std::printf("tour: skip %u wait %u over %u fade %u free %u\n", m.read32(g + 3296), m.read32(0x0C11DF58), m.read32(0x0C11DF0C), m.read32(0x0C11DED0), m.read32(0x0C11DF3C));
            const unsigned guts = m.read32(g + 3252);
            std::printf("tour: still in %d: cutscene %d ending %u pause %u health %d end %u step %u\n", scene, static_cast<int>(m.read32(g + 3276)),
                        m.read32(g + 3304), m.read32(g + 3316), (guts >> 24 & 0x1F) == 0x0C ? static_cast<int>(m.read32(guts + 112)) : -1,
                        m.read32(0x0C11DEEC), m.read32(g + 3348));
        }
        if (t >= frames && !asked) {
            std::printf("tour: scene %d done, untranslated %llu\n", scene, (unsigned long long)sys.untranslated.total());
            const int dir = back ? -1 : 1;
            next += dir;
            if (next == scene) next += dir;
            if (jumps) {  // seeded: the same run again goes the same way
                do next = static_cast<int>(way() % 128); while (next == scene);
                last = --jumps ? 999 : -1;
            }
            if (back ? next < last : next > last) { std::printf("tour: finished\n"); std::fflush(stdout); on = false; dream::host::host_controls().quit(); return; }
            bk::play_level(std::to_string(next)), asked = true;
        }
    }
};
}  // namespace

void bk::dev_vblank(dream::System& sys) {
    static State st;
    static unsigned long v = 0;
    ++v;
    dream::Memory& m = sys.memory;
    static Tour tour;
    if (tour.on) tour.vblank(sys, v);
    for (const Poke& k : st.pokes)
        if (v == k.at || (k.stay && v > k.at)) {
            if (k.size == 1) m.write8(k.addr, static_cast<std::uint8_t>(k.value));
            if (k.size == 2) m.write16(k.addr, static_cast<std::uint16_t>(k.value));
            if (k.size == 4) m.write32(k.addr, k.value);
        }
    if (!st.step || v < st.first || (v - st.first) % st.step) return;
    std::vector<unsigned> buf;
    for (unsigned a = st.lo; a < st.hi; a += 4) buf.push_back(m.read32(a));
    char name[32];
    std::snprintf(name, sizeof name, "/%06lu.ram", v);
    if (FILE* f = std::fopen((st.dir + name).c_str(), "wb")) {
        std::fwrite(buf.data(), 4, buf.size(), f);
        std::fclose(f);
    }
}
