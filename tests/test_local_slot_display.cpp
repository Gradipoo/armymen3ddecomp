// SPDX-License-Identifier: GPL-3.0-or-later
#include "gp0_raster.hpp"

int main() {
    am3d::platform::GpuDisplay view{};
    view.x = 0;
    view.y = 240;
    view.width = 512;
    view.height = 240;
    view.enabled = true;

    const auto full = am3d::platform::local_slot_display(view, 2u);
    if (full.y != 240u || full.height != 240u) {
        return 1;
    }

    const auto top = am3d::platform::local_slot_display(view, 0u);
    if (top.x != 0u || top.y != 240u || top.width != 512u || top.height != 120u) {
        return 2;
    }

    const auto bottom = am3d::platform::local_slot_display(view, 1u);
    if (bottom.x != 0u || bottom.y != 360u || bottom.width != 512u ||
        bottom.height != 120u) {
        return 3;
    }
    if (!bottom.enabled) {
        return 4;
    }
    return 0;
}
