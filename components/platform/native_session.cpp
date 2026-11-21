// SPDX-License-Identifier: GPL-3.0-or-later
#include "native_session.hpp"
#include "front_tim.hpp"
#include "alp1_pad_spawn.hpp"
#include "alp1_terrain_patch.hpp"
#include "alp1_mission_live_movement.hpp"
#include "alp1_mission_startup_trigger.hpp"
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace am3d::platform {

void enter_alp1_session(NativeSession& session, const std::filesystem::path& disc_root) {
    NativeSession next{};
    next.alp1 = true;
    if (!disc_root.empty()) {
        const auto path = disc_root / "DATA/ALP1.PAD";
        if (!std::filesystem::is_regular_file(path))
            throw std::runtime_error("ALP1 entry requires " + path.string());
        const auto spawn = exe::load_alp1_pad_spawn_from_disc_root(disc_root, 1u);
        if (!spawn.ok)
            throw std::runtime_error("could not read ALP1 pad index 1 from " + path.string());
        next.spawn = {spawn.x, spawn.z, spawn.heading};
        next.spawn_from_pad = true;
        const auto patch =
            exe::load_alp1_terrain_patch_from_disc_root(disc_root, spawn.x, spawn.z);
        if (patch.ok) {
            next.terrain = patch.patch;
            next.terrain_loaded = true;
        }
        next.startup_trigger_armed =
            exe::load_alp1_startup_trigger_from_disc_root(disc_root);
    }
    next.world = next.spawn;
    session = next;
}

void step_native_session(NativeSession& session, const PadState& pad) {
    if (session.quit) return;
    session.quit = pad.quit || (pad.connected && (pad.pressed & (1u << 3)));
    if (session.quit) return;
    const std::uint16_t held = pad.connected ? pad.held() : 0u;
    // gap: diagnostic movement replaces retail player/camera updates.
    const int dx = int((held >> 5) & 1u) - int((held >> 7) & 1u);
    const int dy = int((held >> 6) & 1u) - int((held >> 4) & 1u);
    if (session.alp1) {
        if (session.startup_trigger_armed && !session.startup_trigger_fired) {
            session.startup_trigger_fired = true;
            session.startup_marker_green = true;
            session.alternate_color = false;
        }
        const exe::Alp1TerrainPatch* patch =
            session.terrain_loaded ? &session.terrain : nullptr;
        exe::step_alp1_live_buttons_bounded(session.world, held, patch);
        session.x = 240u;
        session.y = 112u;
    } else {
        if (dx < 0 && session.x > 0) --session.x;
        if (dx > 0 && session.x < 496) ++session.x;
        if (dy < 0 && session.y > 0) --session.y;
        if (dy > 0 && session.y < 224) ++session.y;
    }
    if (pad.connected && (pad.pressed & (1u << 14)))
        session.alternate_color = !session.alternate_color;
    ++session.frames;
}

void draw_native_session(const NativeSession& session,
                         const exe::DisplayFillState& drawing, FillVram& vram,
                         const std::uint8_t* front_bytes, std::size_t front_size) {
    exe::fill_display(0x202040u,
        {drawing.origin_x, drawing.origin_y, 0, 0, 512, 240}, vram);
    if (!session.alp1 && front_size != 0 && !paint_front_tim(front_bytes, front_size,
            drawing.origin_x + 234, drawing.origin_y + 56, vram, nullptr))
        throw std::runtime_error("FRONT.TIM does not match the measured format");
    if (session.alp1 && session.terrain_loaded) {
        std::int16_t min_sample = session.terrain.samples.front();
        std::int16_t max_sample = session.terrain.samples.front();
        for (const std::int16_t sample : session.terrain.samples) {
            min_sample = std::min(min_sample, sample);
            max_sample = std::max(max_sample, sample);
        }
        const int range = std::max(1, int(max_sample) - int(min_sample));
        for (std::size_t row = 0u; row < exe::kAlp1TerrainPatchHeight; ++row) {
            for (std::size_t col = 0u; col < exe::kAlp1TerrainPatchWidth; ++col) {
                const std::size_t index = row * exe::kAlp1TerrainPatchWidth + col;
                const std::int16_t sample = session.terrain.samples[index];
                const std::int32_t wx =
                    session.terrain.origin_x + static_cast<std::int32_t>(col);
                const std::int32_t wz =
                    session.terrain.origin_z + static_cast<std::int32_t>(row);
                const std::uint32_t color =
                    0x001010u * static_cast<std::uint32_t>(((int(sample) - int(min_sample)) * 240) / range);
                const unsigned px = static_cast<unsigned>(std::clamp<std::int64_t>(
                    240 + std::int64_t(wx) - session.world.x, 0, 494));
                const unsigned py = static_cast<unsigned>(std::clamp<std::int64_t>(
                    112 - (std::int64_t(wz) - session.world.z), 0, 222));
                exe::fill_display(color,
                    {drawing.origin_x, drawing.origin_y, static_cast<std::uint16_t>(px),
                     static_cast<std::uint16_t>(py), static_cast<std::uint16_t>(px + 2),
                     static_cast<std::uint16_t>(py + 2)}, vram);
            }
        }
    }
    // gap: terrain colors are host diagnostics, not retail textured ground.
    std::uint32_t marker_color = 0xffffffu;
    if (session.alternate_color) {
        marker_color = 0x0000ffu;
    } else if (session.alp1 && session.startup_marker_green) {
        marker_color = 0x00ff00u;
    }
    exe::fill_display(marker_color,
        {drawing.origin_x, drawing.origin_y,
         static_cast<std::uint16_t>(session.x), static_cast<std::uint16_t>(session.y),
         static_cast<std::uint16_t>(session.x + 16),
         static_cast<std::uint16_t>(session.y + 16)}, vram);
}

}  // namespace am3d::platform
