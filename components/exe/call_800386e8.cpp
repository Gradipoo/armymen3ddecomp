// SPDX-License-Identifier: GPL-3.0-or-later
// Not retail-checked. One back edge walks the records at 0x800aa298.
#include "call_800386e8.hpp"

namespace am3d::exe {
namespace {

constexpr std::uint32_t kBase = 0x800aa298u;
constexpr std::uint32_t kStride = 16u;
constexpr std::uint32_t kFlag = 12u;
constexpr std::int32_t kLimit = 200;

}

std::uint32_t call_800386e8(std::uint32_t (*load_word)(std::uint32_t address),
                            void (*store_word)(std::uint32_t address, std::uint32_t value)) {
    std::uint32_t cursor = kBase;
    std::int32_t count = 0;
    for (;;) {
        const std::uint32_t flag = load_word(cursor + kFlag);
        count += 1;
        if (flag == 0u) {
            store_word(cursor + kFlag, 1u);
            return cursor;
        }
        if (count >= kLimit) {
            return 0u;
        }
        cursor += kStride;
    }
}

}
