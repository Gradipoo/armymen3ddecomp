// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

constexpr std::uint32_t kInternCount = 0x800abeacu;
constexpr std::uint32_t kInternTable = 0x800ac6c8u;
constexpr std::uint32_t kInternHashTable = 0x800b5bf4u;
constexpr std::uint32_t kInternAllocWord = 0x800a9ea8u;

// FUN_80076508. Sum of tolower(byte) * table[i % 31] at 0x800b5bf4.
// Empty string returns 0. Not a byte match.
std::uint32_t intern_hash_80076508(std::uint32_t name,
                                   std::uint8_t (*load_byte)(std::uint32_t address),
                                   std::uint32_t (*load_word)(std::uint32_t address));

// FUN_80038b00. Hash the name, return the object for a matching table slot,
// or append hash plus alloc_id() and bump the count. Count at 0x800abeac,
// pairs at 0x800ac6c8. See docs/research/re/call-80038b00.md.
std::uint32_t call_80038b00(std::uint32_t name,
                            std::uint32_t (*load_word)(std::uint32_t address),
                            void (*store_word)(std::uint32_t address, std::uint32_t value),
                            std::uint8_t (*load_byte)(std::uint32_t address),
                            std::uint32_t (*alloc_id)());

}
