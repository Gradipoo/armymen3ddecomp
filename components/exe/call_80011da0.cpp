// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80011da0.hpp"

#include "call_8001201c.hpp"
#include "call_8008d44c.hpp"

namespace am3d::exe {

Play80011da0 call_80011da0(const AnimFrame80011da0* frames, std::int32_t count,
                           std::int32_t index, std::int32_t time, std::int32_t budget,
                           std::int32_t word_at_4, std::int32_t byte_at_e,
                           std::int32_t byte_at_f) {
    Play80011da0 out;
    out.index = index;
    out.time = time;
    while (budget != 0 && out.index >= 0 && out.index < count) {
        const AnimFrame80011da0& frame = frames[out.index];
        const std::int32_t remain = frame.duration - out.time;
        const std::int32_t step = remain < budget ? remain : budget;
        const std::int32_t quot = call_80011fe8(step << 16, frame.duration);
        out.x = call_8001201c(frame.x, quot, out.x);
        out.y = call_8001201c(frame.y, quot, out.y);
        out.z = call_8001201c(frame.z, quot, out.z);
        out.time += step;
        budget -= step;
        if (out.time == frame.duration) {
            out.time = 0;
            out.index += 1;
            if (word_at_4 != 0) {
                if (out.index == byte_at_e + 1) {
                    out.index = byte_at_f;
                }
            } else if (out.index == count - 1) {
                break;
            }
        }
    }
    return out;
}

}
