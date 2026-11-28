// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// SpuSetReverbVoice. Forwards both arguments to _SpuSetAnyVoice with
// 0xcc and 0xcd. See docs/research/re/function-batch-2.md.
std::uint32_t call_80093aa4(
    std::uint32_t first, std::uint32_t second,
    std::uint32_t (*spu_set_any_voice)(std::uint32_t first, std::uint32_t second,
                                       std::uint32_t mode, std::uint32_t flag));

}
