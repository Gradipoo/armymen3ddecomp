// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// printf. Calls prnt with channel 1, the format word, and the three
// following argument words. See docs/research/re/function-batch-2.md.
std::int32_t call_8008031c(std::uint32_t format, std::uint32_t first, std::uint32_t second,
                           std::uint32_t third,
                           std::int32_t (*prnt)(std::int32_t channel, std::uint32_t format,
                                                std::uint32_t* args));

}
