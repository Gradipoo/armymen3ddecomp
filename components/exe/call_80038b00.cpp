// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80038b00.hpp"

namespace am3d::exe {

std::uint32_t intern_hash_80076508(std::uint32_t name,
                                   std::uint8_t (*load_byte)(std::uint32_t address),
                                   std::uint32_t (*load_word)(std::uint32_t address)) {
    std::uint32_t acc = 0u;
    std::uint32_t index = 0u;
    for (;;) {
        const std::uint8_t raw = load_byte(name);
        if (raw == 0u) {
            return acc;
        }
        std::uint32_t folded = raw;
        if (raw >= static_cast<std::uint8_t>('A') && raw <= static_cast<std::uint8_t>('Z')) {
            folded = static_cast<std::uint32_t>(raw) + 32u;
        }
        folded &= 0xffu;
        const std::uint32_t factor = load_word(kInternHashTable + index * 4u);
        acc += folded * factor;
        index += 1u;
        if (index >= 31u) {
            index = 0u;
        }
        name += 1u;
    }
}

std::uint32_t call_80038b00(std::uint32_t name,
                            std::uint32_t (*load_word)(std::uint32_t address),
                            void (*store_word)(std::uint32_t address, std::uint32_t value),
                            std::uint8_t (*load_byte)(std::uint32_t address),
                            std::uint32_t (*alloc_id)()) {
    const std::uint32_t hash = intern_hash_80076508(name, load_byte, load_word);
    const std::int32_t count = static_cast<std::int32_t>(load_word(kInternCount));
    if (count > 0) {
        std::uint32_t slot = kInternTable;
        for (std::int32_t index = 0; index < count; ++index) {
            if (load_word(slot) == hash) {
                return load_word(slot + 4u);
            }
            slot += 8u;
        }
    }
    const std::uint32_t slot = kInternTable + (static_cast<std::uint32_t>(count) << 3);
    store_word(slot, hash);
    const std::uint32_t id = alloc_id();
    store_word(slot + 4u, id);
    store_word(kInternCount, static_cast<std::uint32_t>(count) + 1u);
    return id;
}

}
