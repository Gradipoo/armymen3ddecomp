// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "display_buffers.hpp"
#include "fill_vram.hpp"
#include "pad_state.hpp"
#include "mission_movement_slice.hpp"
#include "alp1_terrain_patch.hpp"
#include "alp1_map_span.hpp"
#include "alp1_scn.hpp"
#include "alpine_walk_state.hpp"
#include "call_80044220.hpp"
#include "call_8007cc18.hpp"
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace am3d::platform {

// Host session. Mission positions use the PAD spawn loader. Up walks the
// loaded clip. Left and Right use the 12-bit heading update. Down, Cross,
// and the camera stay diagnostic.
struct NativeSession {
    unsigned x = 240;
    unsigned y = 112;
    bool alternate_color = false;
    bool quit = false;
    std::uint64_t frames = 0;
    bool alp1 = false;
    bool spawn_from_pad = false;
    exe::MissionMovementStartState spawn{};
    exe::MissionMovementStartState world{};
    bool terrain_loaded = false;
    exe::Alp1TerrainPatch terrain{};
    std::optional<exe::Alp1SpawnGroundTriangle> spawn_ground;
    bool startup_trigger_armed = false;
    // Sizes from the 0x80025af4 suffix walk. Zero means that file was absent.
    std::uint32_t mission_map_bytes = 0;
    std::uint32_t mission_tms_bytes = 0;
    std::uint32_t mission_tms_slots = 0;
    exe::TerrainView terrain_view{};
    bool scenario_player = false;
    std::int32_t scenario_x = 0;
    std::int32_t scenario_z = 0;
    std::int32_t actor_elevation = 0;
    bool actor_elevation_valid = false;
    char model_name[16]{};
    bool startup_trigger_fired = false;
    bool startup_marker_green = false;
    // Forward walk from RIFLE.LCA. Empty until that chunk is read.
    std::vector<exe::AnimFrame80011da0> walk_frames;
    exe::AlpineWalkState walk{};
    exe::Heading80044220 heading{};
    exe::VsyncClock clock{};
};

// Empty root selects an original synthetic spawn at zero. An explicit owner
// root must contain a readable DATA/ALP1.PAD index 1; failures do not fall back.
void enter_alp1_session(NativeSession& session, const std::filesystem::path& disc_root);
void step_native_session(NativeSession& session, const PadState& pad);
void draw_native_session(const NativeSession& session,
                         const exe::DisplayFillState& drawing, FillVram& vram,
                         const std::uint8_t* front_bytes, std::size_t front_size);

}  // namespace am3d::platform
