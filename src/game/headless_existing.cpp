// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8006f12c.hpp"

extern "C" void am3d_headless_reset_scratch(std::uint32_t* words) {
    am3d::exe::call_8006f12c(words);
}
