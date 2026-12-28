// Widescreen: docs/GAME-INTERNALS.md "Projection". The game's library multiplies every 3D vertex by
// distance * aspect.x, and derives the distance from the camera's field of view as
// width / aspect.x / (2 tan(fov/2)). A smaller aspect.x therefore widens the view, once the width is
// smaller by as much while that is worked out. The width also sizes full-screen backgrounds, so it is
// only changed for the duration of that one function.
#include "widescreen.h"

#include <cstdio>
#include <cstdlib>

#include "dream/runtime/system.h"
#include "dreamcomp/hook.h"

namespace {
constexpr float kOriginal = 4.0f / 3.0f;
constexpr std::uint32_t kWidth = 0x0C13E8B4;    // _nj_screen_.w, 640
constexpr std::uint32_t kAspectX = 0x0C13E8E4;  // _nj_aspect_.x, 1
float g_widening = 1.0f;
const bool g_trace = std::getenv("BK_TRACE_ASPECT") != nullptr;

void hold_aspect(dream::Memory& m) {
    // 0 until the library is initialised.
    const float now = dreamcomp::read_f32(m, kAspectX);
    if (now != 0.0f && now != 1.0f / g_widening) dreamcomp::write_f32(m, kAspectX, 1.0f / g_widening);
}
}  // namespace

void bk::set_aspect(dream::System& sys, float aspect) {
    g_widening = aspect > kOriginal + 0.001f ? aspect / kOriginal : 1.0f;
    hold_aspect(sys.memory);
}

// njSetCamera (r4 camera; +24 roll, +28 field of view, 65536 = a full turn, +32 near, +36 far)
DC_HOOK_ENTRY(bk_set_camera) {
    if (g_trace)
        std::printf("camera: pr %08x fov %u near %g far %g\n", c.pr, m.read32(c.r[4] + 28),
                    static_cast<double>(dreamcomp::read_f32(m, c.r[4] + 32)),
                    static_cast<double>(dreamcomp::read_f32(m, c.r[4] + 36)));
    hold_aspect(m);
    dreamcomp::write_f32(m, kWidth, 640.0f / g_widening);
    return false;
}
DC_HOOK_EXIT(bk_set_camera) {
    (void)c;
    dreamcomp::write_f32(m, kWidth, 640.0f);
}

// njSetAspect: the game sets 1 and 0.9 once per scene.
DC_HOOK_EXIT(bk_set_aspect) {
    (void)c;
    hold_aspect(m);
}
