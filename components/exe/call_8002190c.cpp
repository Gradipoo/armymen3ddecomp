// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8002190c.hpp"

#include <cstddef>
#include <cstdint>

namespace am3d::exe {
namespace {

constexpr std::uint32_t kRecordBytes = 0x1c;
constexpr std::uint32_t kRecordModel = 0x14;
constexpr std::uint32_t kSubmitMode = 3;

std::uint32_t load_le(const std::uint8_t* src) {
    return static_cast<std::uint32_t>(src[0]) | (static_cast<std::uint32_t>(src[1]) << 8) |
           (static_cast<std::uint32_t>(src[2]) << 16) | (static_cast<std::uint32_t>(src[3]) << 24);
}

bool covers(std::uint32_t offset, std::uint32_t need, std::size_t bytes) {
    return offset <= bytes && bytes - offset >= need;
}

}

// Behavior reference: docs/research/re/alpine-model-slot.md.
// index is the word at (actor + 0x194) + 8. half_at_0xc is the halfword at +0xc.
// table is the 16-byte slots at 0x8009f170. The name at actor + 0x74 is not an argument.
ModelSlotSubmit call_8002190c(std::uint32_t index, std::int16_t half_at_0xc, const std::uint8_t* table,
                              std::size_t table_bytes) {
    ModelSlotSubmit out{};
    const std::uint32_t offset = index << 4;
    if (half_at_0xc == 0 || table == nullptr || !covers(offset, 8, table_bytes)) {
        return out;
    }
    const std::uint32_t model = load_le(table + offset);
    const std::uint32_t extra = load_le(table + offset + 4);
    if (model == 0 || extra == 0) {
        return out;
    }
    out.model = model;
    out.extra = extra;
    return out;
}

// mode is the word at 0x8009f820. count is the word at actor + 0x1c8.
// table is the 28-byte records at 0x8009f310. record is the loop index.
ModelSlotSubmit call_80021d48(std::uint32_t mode, std::uint32_t count, std::uint32_t record,
                              const std::uint8_t* table, std::size_t table_bytes) {
    ModelSlotSubmit out{};
    const std::uint32_t offset = record * kRecordBytes;
    if (mode != kSubmitMode || record >= count || table == nullptr ||
        !covers(offset, kRecordModel + 8, table_bytes)) {
        return out;
    }
    const std::uint32_t model = load_le(table + offset + kRecordModel);
    const std::uint32_t extra = load_le(table + offset + kRecordModel + 4);
    if (model == 0 || extra == 0) {
        return out;
    }
    out.model = model;
    out.extra = extra;
    return out;
}

}
