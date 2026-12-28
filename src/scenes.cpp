// Which scene the game starts with: docs/GAME-INTERNALS.md "Scenes".
#include "scenes.h"

#include <cstdio>
#include <cstdlib>

#include "dreamcomp/hook.h"

namespace {
const bool g_trace = std::getenv("BK_TRACE_SCENE") != nullptr;
const int g_dev = std::getenv("BK_SCENE") ? std::atoi(std::getenv("BK_SCENE")) : -1;
constexpr std::uint32_t kGame = 0x0C11DFE8;  // -> the game's own state
}  // namespace

// The stage object's constructor (r4 object, r5 scene)
DC_HOOK_ENTRY(bk_stage) {
    const std::uint32_t g = m.read32(kGame);
    if (g_trace)
        std::printf("stage: pr %08x scene %u mode %u saved %u step %u\n", c.pr, c.r[5], m.read32(g + 3268), m.read32(g + 3260), m.read32(0x0C11DEEC));
    if (g_dev >= 0) c.r[5] = static_cast<std::uint32_t>(g_dev);
    return false;
}
