// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// FUN_80044220. The stores at 0x80044418 and 0x80044420 write one
// 12-bit heading to actor +0x144 and +0x146. See
// docs/research/re/call-80044418.md.
//
// input is the signed word at +0x298. turn is the word at +0x268.
// scale is the word at 0x8009f874. FUN_80023c18 stores a counter delta
// there. The Left samples use 0x32, then 0x22, 0x21, 0x21. See
// docs/research/re/heading-ramp.md.
// word_28c and word_21c select the rate divisors. rate_cleared is bit
// 0x80 of the word at *(actor+0x1bc). limit_halved is bit 0x40.
// skipped is a nonzero word at +0x1ec, which bypasses both stores.
//
// The nine-half copy at 0x8004442c and the indirect call at 0x80044488
// are not this update.
struct Heading80044220 {
    std::int16_t heading = 0;
    std::int32_t turn = 0;
    std::int32_t input = 0;
    std::int32_t scale = 0x32;
    std::int32_t word_28c = 0;
    std::int32_t word_21c = 0;
    bool rate_cleared = false;
    bool limit_halved = false;
    bool skipped = false;
};

void call_80044220(Heading80044220& state);

}
