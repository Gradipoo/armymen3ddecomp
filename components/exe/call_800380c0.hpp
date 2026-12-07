// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "call_800381b0.hpp"

#include <cstdint>

namespace am3d::exe {

// Walks the list at slot a0 of the table at 0x800a9fd0. Each node stores the
// key at offset 0, a payload list at offset 4, and the next node at offset 8.
// A key of -2 returns before any load. A missing key calls alloc_key_node,
// which stands in for the v0 of 0x800386e8, and pushes that node. Every other
// key then calls alloc_payload, which stands in for the v0 of 0x80038758, and
// pushes a payload of a2 and a3. This body is not retail-checked.
// See docs/research/re/call-800380c0.md.
void call_800380c0(std::uint32_t index, std::uint32_t key, std::uint32_t first,
                   std::uint32_t second,
                   std::uint32_t (*load_word)(std::uint32_t address),
                   void (*store_word)(std::uint32_t address, std::uint32_t value),
                   std::uint32_t (*alloc_key_node)(),
                   std::uint32_t (*alloc_payload)());

}
