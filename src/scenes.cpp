// Which scene the game starts with, and going to another: docs/GAME-INTERNALS.md "Scenes".
#include "scenes.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>

#include "dream/runtime/sh4/abi.h"
#include "dreamcomp/hook.h"

namespace {
const bool g_trace = std::getenv("BK_TRACE_SCENE") != nullptr;
const int g_dev = std::getenv("BK_SCENE") ? std::atoi(std::getenv("BK_SCENE")) : -1;
std::atomic<int> g_start{-1}, g_warp{-1};

constexpr std::uint32_t kGame = 0x0C11DFE8;     // -> the game's own state
constexpr int kScenes = 128;
int scene_of(const std::string& id) {
    const int scene = id.empty() ? -1 : std::atoi(id.c_str());
    return scene >= 0 && scene < kScenes ? scene : -1;
}
constexpr bool in_ram(std::uint32_t p) { return (p & 0x1F000000) == 0x0C000000; }

// The game cannot leave a level during a cutscene, and its "leave" forgets the actors of a running one: 832 bytes
// each time, until no big block is left. So give them back first, as the cutscene's own end does part by part.
// Returns a part of the running cutscene that still has its actors, or 0.
constexpr std::uint32_t kEndPart = 0x0C060E6C;  // r4 part
std::uint32_t cutscene_part(dream::Memory& m, std::uint32_t g) {
    const std::uint32_t slot = m.read32(g + 3276);
    if (slot >= 24) return 0;  // -1: none is running
    const std::uint32_t scene = m.read32(m.read32(g + 140) + 204 + slot * 4);
    if (!in_ram(scene)) return 0;
    const std::uint32_t parts = m.read32(scene + 24), count = m.read32(scene + 20);
    for (std::uint32_t i = 0; in_ram(parts) && i < count && i < 64; ++i)
        if (const std::uint32_t part = m.read32(parts + i * 4); in_ram(part) && m.read32(part + 32) != 0) return part;
    return 0;
}
}  // namespace

void bk::play_level(const std::string& id) { g_warp = scene_of(id); }
void bk::start_level(const std::string& id) { g_start = scene_of(id); }

// The stage object's constructor (r4 object, r5 scene). New Game asks for scene 0. The constructor itself
// goes from a playable scene to the cutscene before it.
DC_HOOK_ENTRY(bk_stage) {
    const std::uint32_t g = m.read32(kGame);
    if (g_trace)
        std::printf("stage: pr %08x scene %u mode %u saved %u step %u\n", c.pr, c.r[5], m.read32(g + 3268), m.read32(g + 3260), m.read32(0x0C11DEEC));
    const int start = g_dev >= 0 ? g_dev : g_start.load();
    if (start >= 0 && c.r[5] == 0 && m.read32(g + 3268) == 2) c.r[5] = static_cast<std::uint32_t>(start);
    return false;
}

// The game's outer loop, once a frame. Its state is the 16-bit word at +3316: 0 playing, 1 leaving, 2 menus,
// 3 starting the game at the scene in +3260, 4 to 7 the demo. "Leaving" takes everything of the level down,
// so a jump goes 0, 1, 3 and starts as clean as Continue does; the menus' turn is over before they draw.
constexpr std::uint32_t kLoop = 0x0C032F60;
DC_HOOK_ENTRY(bk_loop) {
    static bool leaving = false;
    static std::uint32_t pr = 0, r4 = 0, ended = 0;
    const auto back = [&c] { c.pr = pr, c.r[4] = r4, pr = 0; };
    if (pr) back();  // from the call below, by way of a task switch
    const std::uint32_t g = m.read32(kGame);
    if (!in_ram(g)) return false;
    const std::uint32_t state = m.read16(g + 3316);
    if (state == 0 && !leaving && g_warp >= 0 && m.read32(g + 3268) == 2 && in_ram(m.read32(g + 140))) {
        // A task switch in game code drops the host's stack, this function too, and goes on where the game's return
        // address points. So the call returns to the start of the loop.
        for (std::uint32_t part; (part = cutscene_part(m, g)) != 0 && part != ended;) {
            ended = part, pr = c.pr, r4 = c.r[4];
            c.r[4] = part, c.pr = kLoop;
            dream::sh4::call_indirect(c, m, kEndPart);
            back();
        }
        ended = 0;
        leaving = true;
        m.write32(0x0C11DEEC, 1);  // why: with 0 it would now ask about the memory card
        m.write16(g + 3316, 1);
    } else if (state == 2 && !leaving) {
        g_warp = -1;  // chosen in the menus: New Game starts there (bk_stage)
    } else if (state == 2 && leaving) {
        leaving = false;
        const int to = g_warp.exchange(-1);
        if (to < 0) return false;
        if (g_trace) {
            // The heap's free list: a ring of {next, size in 32-byte units}, 0x0C13E260 -> one of them.
            std::uint32_t total = 0, largest = 0, n = 0;
            const std::uint32_t first = m.read32(0x0C13E260);
            for (std::uint32_t b = first; in_ram(b) && n < 100000;) {
                const std::uint32_t size = m.read32(b + 4) * 32;
                total += size, largest = std::max(largest, size), ++n;
                if ((b = m.read32(b)) == first) break;
            }
            std::printf("scene: jump to %d; heap free %u in %u, largest %u\n", to, total, n, largest);
        }
        m.write32(0x0C11DF6C, 999);  // as the menus set them when Continue is chosen
        m.write32(0x0C11E210, 0);
        m.write32(g + 3260, static_cast<std::uint32_t>(to));
        m.write32(g + 3268, 2);
        m.write16(g + 3316, 3);
    }
    return false;
}
