// Which scene the game starts with, and going to another: docs/GAME-INTERNALS.md "Scenes".
#include "scenes.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>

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
DC_HOOK_ENTRY(bk_loop) {
    static bool leaving = false;
    const std::uint32_t g = m.read32(kGame);
    if (!in_ram(g)) return false;
    const std::uint32_t state = m.read16(g + 3316);
    static std::uint32_t was = ~0u;
    const std::uint32_t now = state | (m.read32(0x0C11E1B4) != 0) << 8;
    if (g_trace && now != was) std::printf("state: %x saved %u\n", was = now, m.read32(g + 3260));
    if (state == 0 && !leaving && g_warp >= 0 && m.read32(g + 3268) == 2 && in_ram(m.read32(g + 140))) {
        leaving = true;
        m.write32(0x0C11DEEC, 1);  // why: with 0 it would now ask about the memory card
        m.write16(g + 3316, 1);
    } else if (state == 2 && leaving) {
        leaving = false;
        const int to = g_warp.exchange(-1);
        if (to < 0) return false;
        if (g_trace) std::printf("scene: jump to %d\n", to);
        m.write32(0x0C11DF6C, 999);  // as the menus set them when Continue is chosen
        m.write32(0x0C11E210, 0);
        m.write32(g + 3260, static_cast<std::uint32_t>(to));
        m.write32(g + 3268, 2);
        m.write16(g + 3316, 3);
    }
    return false;
}
