// SPDX-License-Identifier: GPL-3.0-or-later
#include "alp1_mission_live_movement.hpp"
#include "mission_task8_checkpoint.hpp"
#include "prototype_task_8_mission.hpp"

#include <string>

// Disc-free row 8 checkpoint. No ALP1 file and no SDL.
int main() {
    const am3d::exe::PrototypeTask8MissionResult mission =
        am3d::exe::run_prototype_task_8_mission_slice();
    if (mission.spawn_x != 50 || mission.spawn_z != 1252 || mission.spawn_heading != 50) {
        return 1;
    }
    if (mission.spawn_from_pad || mission.frames_run != 8u) {
        return 2;
    }
    const am3d::exe::Alp1HeadingStep forward =
        am3d::exe::alp1_cross_forward_step(mission.spawn_heading);
    if (mission.final_state.x != 50 + 4 * forward.dx ||
        mission.final_state.z != 1252 + 4 * forward.dz ||
        mission.final_state.heading != 50) {
        return 3;
    }
    if (mission.mission_path_gpr != 0x800bfdbcu) {
        return 4;
    }
    const std::string line = am3d::exe::format_mission_task8_checkpoint(mission);
    if (line != "Alp1 50 1252 50 98 1292 50 8 0 0x800bfdbc\n") {
        return 5;
    }
    return 0;
}
