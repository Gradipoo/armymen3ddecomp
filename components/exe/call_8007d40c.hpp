// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Waits until two samples of timer id differ. An id of 4 or more returns
// before the record load. A nonzero word at 0x800e1940 + id * 20 returns
// before any sample. The first sample is outside the back edge. The edge
// repeats the second sample while it still equals the first. This body is
// not retail-checked. See docs/research/re/function-batch-tier3.md.
void call_8007d40c(std::uint32_t id,
                   std::uint32_t (*load_word)(std::uint32_t address),
                   std::uint32_t (*sample)(std::uint32_t id));

}
