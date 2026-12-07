// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Addend FUN_8007cc18 applies to the word at 0x800e196c.
// The three arguments are the words at 0x800e1968, 0x8007f9ac, and
// 0x800e19a8. See docs/research/re/call-8007cc18.md.
// call_80023d54 clamps the difference of two samples. This does not.
std::uint32_t call_8007cc18(std::uint32_t word_at_800e1968,
                            std::uint32_t word_at_8007f9ac,
                            std::uint32_t& word_at_800e19a8);

// One VSync of FUN_8007cc18, accumulated, then the clamp at 0x80023d54.
// mode is the word at 0x8007f9ac. The Left holds match mode not equal
// to 0x32: three VSyncs sum to 0x32, and the next two-VSync gaps sum
// to 0x22, then 0x21, then 0x21. The dispatcher that chooses the gap
// is not this helper.
struct VsyncClock {
    std::uint32_t gate = 0;
    std::uint32_t mode = 0;
    std::uint32_t phase = 0;
    std::uint32_t counter = 0;
    std::uint32_t previous = 0;
};

std::uint32_t vsync_sample(VsyncClock& clock, std::uint32_t vsyncs);

}
