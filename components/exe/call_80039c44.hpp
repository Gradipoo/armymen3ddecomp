// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

constexpr std::uint32_t kScriptOn = 0x800c0a2cu;
constexpr std::uint32_t kScriptAll = 0x800c0a30u;
constexpr std::uint32_t kScriptOff = 0x800c0a34u;
constexpr std::uint32_t kScriptGo = 0x800c0a3cu;
constexpr std::uint32_t kScriptStop = 0x800c0a40u;
constexpr std::uint32_t kScriptDone = 0x800c0a48u;
constexpr std::uint32_t kScriptHit = 0x800c0a50u;
constexpr std::uint32_t kScriptKilled = 0x800c0a58u;
constexpr std::uint32_t kScriptVisoff = 0x800c0a60u;
constexpr std::uint32_t kScriptVison = 0x800c0a68u;
constexpr std::uint32_t kScriptGet = 0x800c0a70u;
constexpr std::uint32_t kScriptDrop = 0x800c0a78u;
constexpr std::uint32_t kScriptAxed = 0x800c0a80u;

constexpr std::uint32_t kHashAll = 0xd9795199u;
constexpr std::uint32_t kHashNull = 0xf4c4616du;

struct ScriptParse80039c44 {
    std::uint32_t (*hash)(std::uint32_t name);
    std::int32_t (*strncmp)(std::uint32_t left, std::uint32_t right, std::uint32_t count);
    std::int32_t (*strcmp)(std::uint32_t left, std::uint32_t right);
    std::int32_t (*strlen)(std::uint32_t name);
    std::uint32_t (*lookup_actor)(std::uint32_t name);
    std::uint32_t (*lookup_trigger)(std::uint32_t name);
    std::uint32_t (*combine_pair)(std::uint32_t left, std::uint32_t right);
    std::uint32_t (*lookup_axed)(std::uint32_t name);
    std::uint32_t (*combine_axed)(std::uint32_t left, std::uint32_t right);
    std::uint32_t (*intern)(std::uint32_t name);
    std::uint8_t (*load_byte)(std::uint32_t address);
    void (*store_byte)(std::uint32_t address, std::uint8_t value);
    std::uint32_t (*load_word)(std::uint32_t address);
    void (*store_word)(std::uint32_t address, std::uint32_t value);
};

// FUN_80039c44. Classifies a script token. Hash shortcuts are "all" and
// "null". Prefixes intern the remainder. See docs/research/re/call-80039c44.md.
std::uint32_t call_80039c44(std::uint32_t name, std::uint32_t type_out,
                            std::uint32_t value_out, const ScriptParse80039c44& hooks);

}
