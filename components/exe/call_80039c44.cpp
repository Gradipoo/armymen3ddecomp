// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80039c44.hpp"

namespace am3d::exe {
namespace {

struct Prefix {
    std::uint32_t address;
    std::uint32_t length;
    std::uint32_t type;
    std::uint8_t kind;
};

constexpr std::uint8_t kActor = 1;
constexpr std::uint8_t kTrigger = 2;
constexpr std::uint8_t kGet = 3;
constexpr std::uint8_t kDrop = 4;
constexpr std::uint8_t kAxed = 5;

const Prefix kPrefixes[] = {
    {kScriptOn, 3u, 1u, kActor},
    {kScriptOff, 4u, 2u, kActor},
    {kScriptGo, 3u, 0xbu, kTrigger},
    {kScriptStop, 5u, 0xcu, kTrigger},
    {kScriptDone, 5u, 0xdu, kTrigger},
    {kScriptHit, 4u, 4u, kTrigger},
    {kScriptKilled, 7u, 3u, kTrigger},
    {kScriptVisoff, 7u, 6u, kTrigger},
    {kScriptVison, 6u, 5u, kTrigger},
    {kScriptGet, 4u, 9u, kGet},
    {kScriptDrop, 5u, 0xau, kDrop},
    {kScriptAxed, 5u, 0x11u, kAxed},
};

std::uint32_t scan_underscore(std::uint32_t name, std::uint32_t start,
                              const ScriptParse80039c44& hooks) {
    const std::int32_t length = hooks.strlen(name);
    std::uint32_t found = 0u;
    for (std::uint32_t index = start; static_cast<std::int32_t>(index) < length; ++index) {
        if (hooks.load_byte(name + index) == 0x5fu) {
            found = index;
        }
    }
    return found;
}

std::uint32_t split_names(std::uint32_t name, std::uint32_t prefix_len, std::uint8_t kind,
                          const ScriptParse80039c44& hooks) {
    const std::uint32_t cut = scan_underscore(name, prefix_len, hooks);
    const std::uint32_t second = name + cut;
    hooks.store_byte(second, 0u);
    const std::uint32_t first_id = hooks.lookup_trigger(name + prefix_len);
    std::uint32_t value = 0u;
    if (kind == kAxed) {
        const std::uint32_t second_id = hooks.lookup_axed(second + 1u);
        value = hooks.combine_axed(first_id, second_id);
    } else {
        const std::uint32_t second_id = hooks.lookup_trigger(second + 1u);
        value = hooks.combine_pair(first_id, second_id);
    }
    hooks.store_byte(second, 0x5fu);
    return value;
}

}

std::uint32_t call_80039c44(std::uint32_t name, std::uint32_t type_out,
                            std::uint32_t value_out, const ScriptParse80039c44& hooks) {
    const std::uint32_t hash = hooks.hash(name);
    if (hash == kHashAll) {
        hooks.store_word(type_out, 8u);
        hooks.store_word(value_out, 0xffffffffu);
        return 1u;
    }
    if (hash == kHashNull) {
        hooks.store_word(type_out, 8u);
        hooks.store_word(value_out, 0xfffffffeu);
        return 1u;
    }
    for (const Prefix& prefix : kPrefixes) {
        if (hooks.strncmp(name, prefix.address, prefix.length) != 0) {
            continue;
        }
        hooks.store_word(type_out, prefix.type);
        const std::uint32_t rest = name + prefix.length;
        if (prefix.kind == kActor || prefix.kind == kTrigger) {
            if (hooks.strcmp(rest, kScriptAll) == 0) {
                hooks.store_word(value_out, 0xffffffffu);
                return 1u;
            }
            const std::uint32_t value = prefix.kind == kActor ? hooks.lookup_actor(rest)
                                                             : hooks.lookup_trigger(rest);
            hooks.store_word(value_out, value);
            return 1u;
        }
        hooks.store_word(value_out, split_names(name, prefix.length, prefix.kind, hooks));
        return 1u;
    }
    hooks.store_word(type_out, 8u);
    if (hooks.strcmp(name, kScriptAll) == 0) {
        hooks.store_word(value_out, 0xffffffffu);
        return 1u;
    }
    hooks.store_word(value_out, hooks.intern(name));
    return 1u;
}

}
