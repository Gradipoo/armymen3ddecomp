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

void call_80011cd4(std::uint32_t object, const GuestMem80011da0& mem) {
    const std::uint8_t queued = mem.lbu(object + 0x21u);
    if (queued == 0u) {
        return;
    }
    const std::uint8_t head = mem.lbu(object + 0x22u);
    std::int32_t slot = static_cast<std::int32_t>(head) - static_cast<std::int32_t>(queued) + 1;
    if (slot < 0) {
        slot = static_cast<std::int32_t>(head) - static_cast<std::int32_t>(queued) + 10;
    }
    const std::uint8_t packed = mem.lbu(object + static_cast<std::uint32_t>(slot) + 0x23u);
    mem.sb(object + 0x1eu, packed & 0x7fu);
    const std::uint8_t reverse = packed >> 7;
    mem.sb(object + 0x20u, reverse);
    const std::uint32_t table = mem.lw(mem.lw(object));
    const std::int32_t index = mem.lb(object + 0x1eu);
    const std::uint32_t anim = mem.lw(table + static_cast<std::uint32_t>(index << 2) + 0x28u);
    if (anim != 0u) {
        if (reverse == 0u) {
            mem.sb(object + 0x1fu, 0u);
            mem.sh(object + 0x1cu, 0u);
        } else {
            const std::uint8_t last = static_cast<std::uint8_t>(mem.lbu(anim + 0xcu) - 2u);
            mem.sb(object + 0x1fu, last);
            const std::int32_t scaled = static_cast<std::int32_t>(static_cast<std::int8_t>(last)) << 1;
            const std::uint16_t duration = mem.lhu(mem.lw(anim + 0x1cu) + static_cast<std::uint32_t>(scaled));
            mem.sh(object + 0x1cu, static_cast<std::uint16_t>(duration - 1u));
        }
    }
    mem.sb(object + 0x21u, static_cast<std::uint8_t>(queued - 1u));
}

namespace {

std::uint16_t add_scaled(std::int16_t half, std::int32_t quot, std::uint16_t current) {
    return call_8001201c(half, quot, current);
}

std::uint16_t sub_scaled(std::int16_t half, std::int32_t quot, std::uint16_t current) {
    const std::int64_t product =
        static_cast<std::int64_t>(half) * static_cast<std::int64_t>(quot);
    const std::int32_t shifted = static_cast<std::int32_t>(product) >> 16;
    return static_cast<std::uint16_t>(static_cast<std::uint32_t>(current) -
                                      static_cast<std::uint32_t>(shifted));
}

std::int32_t half_index(std::int8_t index) {
    return static_cast<std::int32_t>(index) << 1;
}

}

void anim_object_80011da0(std::uint32_t object, const GuestMem80011da0& mem) {
    mem.sh(object + 0x18u, 0u);
    mem.sh(object + 0x16u, 0u);
    mem.sh(object + 0x14u, 0u);
    const std::uint32_t table = mem.lw(mem.lw(object));
    const std::int32_t slot = mem.lb(object + 0x1eu);
    std::uint32_t anim = mem.lw(table + static_cast<std::uint32_t>(slot << 2) + 0x28u);
    if (anim != 0u) {
        const std::uint8_t count = mem.lbu(anim + 0xcu);
        if (count >= 2u) {
            const std::int32_t last = static_cast<std::int32_t>(count) - 2;
            if (last < mem.lb(object + 0x1fu)) {
                mem.sb(object + 0x1fu, static_cast<std::uint8_t>(last));
                const std::uint16_t duration =
                    mem.lhu(mem.lw(anim + 0x1cu) + static_cast<std::uint32_t>(half_index(
                        static_cast<std::int8_t>(last))));
                mem.sh(object + 0x1cu, static_cast<std::uint16_t>(duration - 1u));
            }
        }
        if (count == 1u) {
            mem.sh(object + 0x1cu, 0u);
            mem.sb(object + 0x20u, static_cast<std::uint8_t>(mem.lbu(object + 0x20u) | 2u));
        }
    }
    if (mem.lb(object + 0x1fu) < 0) {
        mem.sb(object + 0x1fu, 0u);
        mem.sh(object + 0x1cu, 0u);
    }
    if ((mem.lbu(object + 0x20u) & 2u) != 0u) {
        call_80011cd4(object, mem);
        if ((mem.lbu(object + 0x20u) & 2u) != 0u) {
            return;
        }
    }
    if (anim == 0u) {
        return;
    }
    std::int32_t budget = static_cast<std::int32_t>(mem.lw(kAnimBudget8009f874));
    if (budget == 0) {
        return;
    }
    while (budget != 0) {
        const std::int8_t index = mem.lb(object + 0x1fu);
        const std::uint32_t durations = mem.lw(anim + 0x1cu);
        const std::uint32_t disp = mem.lw(anim + 0x20u);
        std::uint16_t duration;
        std::int16_t fx;
        std::int16_t fy;
        std::int16_t fz;
        if (mem.lw(anim + 4u) == 1u && (mem.lbu(object + 0x20u) & 4u) == 0u &&
            index == static_cast<std::int8_t>(mem.lbu(anim + 0xeu))) {
            duration = mem.lhu(durations + static_cast<std::uint32_t>(half_index(index)) - 2u);
            const std::uint32_t prev = disp + static_cast<std::uint32_t>(index << 3) - 8u;
            fx = static_cast<std::int16_t>(mem.lhu(prev));
            fy = static_cast<std::int16_t>(mem.lhu(prev + 2u));
            fz = static_cast<std::int16_t>(mem.lhu(prev + 4u));
        } else {
            duration = mem.lhu(durations + static_cast<std::uint32_t>(half_index(index)));
            const std::uint32_t rec = disp + static_cast<std::uint32_t>(index << 3);
            fx = static_cast<std::int16_t>(mem.lhu(rec));
            fy = static_cast<std::int16_t>(mem.lhu(rec + 2u));
            fz = static_cast<std::int16_t>(mem.lhu(rec + 4u));
        }
        const bool reverse = (mem.lbu(object + 0x20u) & 1u) != 0u;
        std::int32_t remain = reverse ? static_cast<std::int32_t>(mem.lhu(object + 0x1cu))
                                      : static_cast<std::int32_t>(duration) -
                                            static_cast<std::int32_t>(mem.lhu(object + 0x1cu));
        std::int32_t step = remain;
        if (budget < step) {
            step = budget;
        }
        const std::int32_t quot = call_80011fe8(step << 16, static_cast<std::int32_t>(duration));
        bool clip_ended = false;
        if (!reverse) {
            mem.sh(object + 0x14u, add_scaled(fx, quot, mem.lhu(object + 0x14u)));
            mem.sh(object + 0x16u, add_scaled(fy, quot, mem.lhu(object + 0x16u)));
            mem.sh(object + 0x18u, add_scaled(fz, quot, mem.lhu(object + 0x18u)));
            const std::uint16_t time =
                static_cast<std::uint16_t>(mem.lhu(object + 0x1cu) + static_cast<std::uint16_t>(step));
            mem.sh(object + 0x1cu, time);
            if (time == duration) {
                mem.sh(object + 0x1cu, 0u);
                mem.sb(object + 0x1fu, static_cast<std::uint8_t>(mem.lbu(object + 0x1fu) + 1u));
                if (mem.lw(anim + 4u) == 0u || (mem.lbu(object + 0x20u) & 4u) != 0u) {
                    if (mem.lb(object + 0x1fu) ==
                        static_cast<std::int8_t>(mem.lbu(anim + 0xcu) - 1u)) {
                        mem.sb(object + 0x20u, static_cast<std::uint8_t>(mem.lbu(object + 0x20u) | 2u));
                        mem.sb(object + 0x1fu, static_cast<std::uint8_t>(mem.lbu(object + 0x1fu) - 1u));
                        const std::int8_t ended = mem.lb(object + 0x1fu);
                        const std::uint16_t last =
                            mem.lhu(durations + static_cast<std::uint32_t>(half_index(ended)));
                        mem.sh(object + 0x1cu, static_cast<std::uint16_t>(last - 1u));
                        clip_ended = true;
                    }
                } else if (mem.lb(object + 0x1fu) ==
                           static_cast<std::int8_t>(mem.lbu(anim + 0xeu) + 1)) {
                    mem.sb(object + 0x1fu, mem.lbu(anim + 0xfu));
                }
            }
        } else {
            mem.sh(object + 0x14u, sub_scaled(fx, quot, mem.lhu(object + 0x14u)));
            mem.sh(object + 0x16u, sub_scaled(fy, quot, mem.lhu(object + 0x16u)));
            mem.sh(object + 0x18u, sub_scaled(fz, quot, mem.lhu(object + 0x18u)));
            const std::uint16_t time =
                static_cast<std::uint16_t>(mem.lhu(object + 0x1cu) - static_cast<std::uint16_t>(step));
            mem.sh(object + 0x1cu, time);
            if (time == 0u) {
                mem.sb(object + 0x1fu, static_cast<std::uint8_t>(mem.lbu(object + 0x1fu) - 1u));
                const std::int8_t ended = mem.lb(object + 0x1fu);
                const std::uint16_t last =
                    mem.lhu(durations + static_cast<std::uint32_t>(half_index(ended)));
                mem.sh(object + 0x1cu, static_cast<std::uint16_t>(last - 1u));
                if (mem.lw(anim + 4u) == 0u || (mem.lbu(object + 0x20u) & 4u) != 0u) {
                    if (ended < 0) {
                        mem.sb(object + 0x1fu, 0u);
                        mem.sh(object + 0x1cu, 0u);
                        mem.sb(object + 0x20u, static_cast<std::uint8_t>(mem.lbu(object + 0x20u) | 2u));
                        clip_ended = true;
                    }
                } else if (ended == static_cast<std::int8_t>(mem.lbu(anim + 0xfu) - 1u)) {
                    mem.sb(object + 0x1fu, mem.lbu(anim + 0xeu));
                    const std::int8_t wrapped = mem.lb(object + 0x1fu);
                    const std::uint16_t wrap_dur =
                        mem.lhu(durations + static_cast<std::uint32_t>(half_index(wrapped)) - 2u);
                    mem.sh(object + 0x1cu, static_cast<std::uint16_t>(wrap_dur - 1u));
                }
            }
        }
        if (clip_ended) {
            budget = step;
        }
        budget -= step;
    }
}

}
