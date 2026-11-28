// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007cc18.hpp"

#include "call_8007d234.hpp"

namespace am3d::exe {

std::uint32_t call_8007cc18(std::uint32_t word_at_800e1968,
                            std::uint32_t word_at_8007f9ac,
                            std::uint32_t& word_at_800e19a8) {
    // gap: jal 0x8007cbbc at 0x8007cce8 is past this addend.
    // bne at 0x8007cc34. The delay slot clears the addend.
    if (word_at_800e1968 != 0) {
        return 0;
    }
    // beq at 0x8007cc48. The delay slot selects 0x14.
    if (word_at_8007f9ac == 0x32u) {
        return 0x14u;
    }
    // slti at 0x8007cc58, then bne at 0x8007cc5c.
    if (static_cast<std::int32_t>(word_at_800e19a8) < 2) {
        word_at_800e19a8 += 1u;
        return 0x11u;
    }
    word_at_800e19a8 = 0;
    return 0x10u;
}

std::uint32_t vsync_sample(VsyncClock& clock, std::uint32_t vsyncs) {
    for (std::uint32_t i = 0; i < vsyncs; ++i) {
        clock.counter += call_8007cc18(clock.gate, clock.mode, clock.phase);
    }
    const std::uint32_t delta = call_80023d54(clock.previous, clock.counter);
    clock.previous = clock.counter;
    return delta;
}

}
