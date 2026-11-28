// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

namespace am3d::exe {

struct ModelSlotSubmit {
    std::uint32_t model;
    std::uint32_t extra;
};

ModelSlotSubmit call_8002190c(std::uint32_t index, std::int16_t half_at_0xc, const std::uint8_t* table,
                              std::size_t table_bytes);

ModelSlotSubmit call_80021d48(std::uint32_t mode, std::uint32_t count, std::uint32_t record,
                              const std::uint8_t* table, std::size_t table_bytes);

}
