// SPDX-License-Identifier: GPL-3.0-or-later
#include "native_session.hpp"
#include "front_tim.hpp"
#include "alp1_pad_spawn.hpp"
#include "alp1_terrain_patch.hpp"
#include "alp1_mission_live_movement.hpp"
#include "alp1_mission_startup_trigger.hpp"
#include "mission_pack.hpp"
#include "alp1_map_span.hpp"
#include "alp1_scn.hpp"
#include "rifle_lca.hpp"
#include "call_80043df4.hpp"
#include "call_80044220.hpp"
#include <cstdio>
#include <fstream>
#include <vector>
#include <algorithm>
#include <stdexcept>

namespace am3d::platform {

namespace {

struct ScreenPoint {
    std::int64_t x;
    std::int64_t y;
};

std::int64_t edge(ScreenPoint from, ScreenPoint to, ScreenPoint point) {
    return (to.x - from.x) * (point.y - from.y) -
           (to.y - from.y) * (point.x - from.x);
}

void draw_spawn_ground(const NativeSession& session,
                       const exe::DisplayFillState& drawing, FillVram& vram) {
    using Triangle = exe::Alp1SpawnGroundTriangle;
    // gap: host projection pairs the retained idle query with the PAD marker.
    constexpr Triangle synthetic{{0, 0, 0}};
    const auto triangle = session.spawn_ground.value_or(synthetic);
    const auto& elevation = triangle.elevations;
    const int query_elevation =
        (elevation[0] * Triangle::query_row_fraction +
         elevation[1] * (Triangle::cell_size - Triangle::query_column_fraction -
                         Triangle::query_row_fraction) +
         elevation[2] * Triangle::query_column_fraction) / Triangle::cell_size;
    const std::int64_t x = 240 + std::int64_t(session.spawn.x) - session.world.x;
    const std::int64_t y = 112 - (std::int64_t(session.spawn.z) - session.world.z);
    const auto project = [&](int column, int row, int sample) -> ScreenPoint {
        return {x + (column - Triangle::query_column_fraction) / 16,
                y + (row - Triangle::query_row_fraction) / 16 -
                    (sample - query_elevation) / 8};
    };
    auto a = project(0, Triangle::cell_size, elevation[0]);
    auto b = project(0, 0, elevation[1]);
    const auto c = project(Triangle::cell_size, 0, elevation[2]);
    const auto area = edge(a, b, c);
    if (area == 0) return;
    if (area < 0) std::swap(a, b);
    const auto left = std::max<std::int64_t>(0, a.x);
    const auto right = std::min<std::int64_t>(511, c.x);
    const auto top = std::max<std::int64_t>(0, std::min({a.y, b.y, c.y}));
    const auto bottom = std::min<std::int64_t>(239, std::max({a.y, b.y, c.y}));
    constexpr std::uint16_t ground_color = 0x2a8a;
    for (auto py = top; py <= bottom; ++py) {
        for (auto px = left; px <= right; ++px) {
            const ScreenPoint point{px, py};
            if (edge(a, b, point) >= 0 && edge(b, c, point) >= 0 && edge(c, a, point) >= 0) {
                vram.write_pixel((drawing.origin_x + static_cast<unsigned>(px)) % FillVram::width,
                                 (drawing.origin_y + static_cast<unsigned>(py)) % FillVram::height,
                                 ground_color);
            }
        }
    }
}

}  // namespace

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
        next.spawn_ground = exe::load_alp1_spawn_ground_triangle(disc_root);
        next.startup_trigger_armed =
            exe::load_alp1_startup_trigger_from_disc_root(disc_root);
        const auto pack = exe::load_mission_pack_from_disc_root(disc_root, "ALP", 1);
        next.mission_map_bytes = pack.map_bytes;
        next.mission_tms_bytes = pack.tms_bytes;
        next.mission_tms_slots = pack.tms_name_slots;
        const auto player = exe::load_alp1_scn_player(disc_root);
        if (player.ok) {
            next.scenario_player = true;
            next.scenario_x = player.world_x;
            next.scenario_z = player.world_z;
            char lowered[16]{};
            for (std::size_t i = 0; i < sizeof lowered - 1u && player.name[i] != 0; ++i) {
                char ch = player.name[i];
                if (ch >= 'A' && ch <= 'Z')
                    ch = static_cast<char>(ch - 'A' + 'a');
                lowered[i] = ch;
            }
            const char* model = exe::actor_model_name(lowered);
            std::snprintf(next.model_name, sizeof next.model_name, "%s", model);
            next.terrain_view = exe::load_alp1_terrain_view(disc_root, player.cell_x, player.cell_y);
            std::ifstream map_in(disc_root / "DATA" / "ALP1.MAP", std::ios::binary);
            if (map_in) {
                std::vector<std::uint8_t> map((std::istreambuf_iterator<char>(map_in)),
                                              std::istreambuf_iterator<char>());
                const std::size_t need =
                    exe::kMapHeader + static_cast<std::size_t>(exe::kMapGrid) * exe::kMapGrid * 4u;
                if (map.size() >= need) {
                    std::vector<std::uint32_t> cells(exe::kMapGrid * exe::kMapGrid);
                    for (std::size_t i = 0; i < cells.size(); ++i) {
                        const std::size_t at = exe::kMapHeader + i * 4u;
                        cells[i] = static_cast<std::uint32_t>(map[at]) |
                                   (static_cast<std::uint32_t>(map[at + 1]) << 8) |
                                   (static_cast<std::uint32_t>(map[at + 2]) << 16) |
                                   (static_cast<std::uint32_t>(map[at + 3]) << 24);
                    }
                    next.actor_elevation =
                        exe::map_ground_height(cells.data(), player.world_x, player.world_z);
                    next.actor_elevation_valid = true;
                }
            }
        } else {
            next.terrain_view = exe::load_alp1_terrain_view(disc_root, 128u, 128u);
        }
        std::ifstream mdl_in(disc_root / "DATA" / "ALP1.MDL", std::ios::binary);
        if (mdl_in) {
            std::vector<std::uint8_t> mdl((std::istreambuf_iterator<char>(mdl_in)),
                                          std::istreambuf_iterator<char>());
            std::int32_t count = 0;
            exe::LcaCursor cursor;
            if (exe::read_rifle_walk_clip(mdl.data(), mdl.size(), next.walk_frames, count, &cursor)) {
                next.walk.count = count;
                next.walk.heading = 0;
                next.walk.word_at_4 = cursor.mode != 0 ? 1 : 0;
                next.walk.byte_at_e = cursor.at_e;
                next.walk.byte_at_f = cursor.at_f;
            }
        }
    }
    next.world = next.spawn;
    if (next.scenario_player) {
        exe::ActorPlace placed{};
        exe::actor_place(placed, next.scenario_x, next.scenario_z, 0);
        next.world.x = placed.x;
        next.world.z = placed.z;
        // The record's flag byte is not a proven heading.
        next.world.heading = 0;
    }
    session = next;
}

void step_native_session(NativeSession& session, const PadState& pad) {
    if (session.quit) return;
    session.quit = pad.quit || (pad.connected && (pad.pressed & (1u << 3)));
    if (session.quit) return;
    const std::uint16_t held = pad.connected ? pad.held() : 0u;
    // gap: down and Cross still use the diagnostic mover.
    // Up walks the loaded clip. Left and Right update the 12-bit heading.
    const int dx = int((held >> 5) & 1u) - int((held >> 7) & 1u);
    const int dy = int((held >> 6) & 1u) - int((held >> 4) & 1u);
    if (session.alp1) {
        if (session.startup_trigger_armed && !session.startup_trigger_fired) {
            session.startup_trigger_fired = true;
            session.startup_marker_green = true;
            session.alternate_color = false;
        }
        // The PAD patch is around the ambush marker. It must not clamp the
        // scenario actor.
        const exe::Alp1TerrainPatch* patch =
            (session.scenario_player || !session.terrain_loaded) ? nullptr : &session.terrain;
        std::uint16_t diagnostic = held;
        if (!session.walk_frames.empty()) {
            // One retail step is three VSyncs. Host frames between those
            // steps do not advance the clip or the heading.
            if ((session.frames % 3u) == 0u) {
                // gap: the signed byte at pad record +0xa is not read here.
                // gap: the dispatcher that sometimes samples after two VSyncs
                // is not reconstructed. This host step still runs every third
                // frame and consumes three callback addends.
                const std::uint32_t delta = exe::vsync_sample(session.clock, 3);
                session.heading.input = exe::turn_word_80043df4(held, 0);
                session.heading.scale = static_cast<std::int32_t>(delta);
                session.walk.budget = static_cast<std::int32_t>(delta);
                session.walk.heading = session.heading.heading;
                session.walk.frames = session.walk_frames.data();
                if ((held & (1u << 4)) != 0u) {
                    session.walk.position.x = static_cast<std::uint32_t>(session.world.x);
                    session.walk.position.z = static_cast<std::uint32_t>(session.world.z);
                    exe::step_alpine_forward(session.walk);
                    session.world.x = static_cast<std::int32_t>(session.walk.position.x);
                    session.world.z = static_cast<std::int32_t>(session.walk.position.z);
                }
                exe::call_80044220(session.heading);
            }
            diagnostic = static_cast<std::uint16_t>(
                held & ~std::uint16_t((1u << 4) | (1u << 5) | (1u << 7)));
        }
        exe::step_alp1_live_buttons_bounded(session.world, diagnostic, patch);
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
    if (session.alp1) {
        if (!session.scenario_player)
            draw_spawn_ground(session, drawing, vram);
        if (session.terrain_view.ok) {
            const auto& view = session.terrain_view;
            for (unsigned y = 0; y < view.height; ++y) {
                for (unsigned x = 0; x < view.width; ++x) {
                    const std::uint16_t color = view.pixels[y * view.width + x];
                    if (color == 0)
                        continue;
                    vram.write_pixel(drawing.origin_x + 16u + x, drawing.origin_y + 80u + y, color);
                }
            }
        }
    }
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
