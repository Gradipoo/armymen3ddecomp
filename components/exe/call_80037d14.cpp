// SPDX-License-Identifier: GPL-3.0-or-later
// Not retail-checked. One back edge walks the index list at 0x800abe98.
#include "call_80037d14.hpp"

namespace am3d::exe {
namespace {

constexpr std::uint32_t kTable = 0x800aa018u;
constexpr std::uint32_t kHead = 0x800abe98u;
constexpr std::uint32_t kEnd = 0xffffffffu;

std::uint32_t record(std::uint32_t index) {
    return kTable + index * 20u;
}

}

void call_80037d14(std::uint32_t index,
                   std::uint32_t (*load_word)(std::uint32_t address),
                   void (*store_word)(std::uint32_t address, std::uint32_t value)) {
    std::uint32_t link = kHead;
    if (load_word(link) != kEnd) {
        const std::uint32_t key = load_word(record(index));
        for (;;) {
            const std::uint32_t current = load_word(link);
            const std::uint32_t current_key = load_word(record(current));
            if (static_cast<std::int32_t>(key) < static_cast<std::int32_t>(current_key)) {
                break;
            }
            link = record(current) + 16u;
            if (load_word(link) == kEnd) {
                break;
            }
        }
    }
    store_word(record(index) + 16u, load_word(link));
    store_word(link, index);
}

}
