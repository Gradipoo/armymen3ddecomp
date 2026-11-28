// SPDX-License-Identifier: GPL-3.0-or-later
// Not retail-checked. The back edge repeats while the two samples match.
#include "call_8007d40c.hpp"

namespace am3d::exe {
namespace {

constexpr std::uint32_t kRecordBase = 0x800e1940u;
constexpr std::uint32_t kRecordStride = 20u;

}

void call_8007d40c(std::uint32_t id,
                   std::uint32_t (*load_word)(std::uint32_t address),
                   std::uint32_t (*sample)(std::uint32_t id)) {
    if (id >= 4u) {
        return;
    }
    const std::uint32_t record = kRecordBase + id * kRecordStride;
    if (load_word(record) != 0u) {
        return;
    }
    const std::uint32_t first = sample(id);
    std::uint32_t next = first;
    do {
        next = sample(id);
    } while (next == first);
}

}

