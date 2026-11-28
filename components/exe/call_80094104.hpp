// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// SpuSetKeyOnWithAttr. Calls SpuSetVoiceAttr, then SpuSetKey with 1 and
// the word at the start of the attribute record.
// See docs/research/re/function-batch-2.md.
std::uint32_t call_80094104(const std::uint8_t* attr,
                            void (*spu_set_voice_attr)(const std::uint8_t* attr),
                            std::uint32_t (*spu_set_key)(std::uint32_t on, std::uint32_t voice));

}
