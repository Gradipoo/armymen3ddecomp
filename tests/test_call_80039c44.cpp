// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80038b00.hpp"
#include "call_80039c44.hpp"

#include <cstdint>
#include <cstring>
#include <map>
#include <string>

namespace {

std::map<std::uint32_t, std::uint8_t> ram;

void store_byte(std::uint32_t address, std::uint8_t value) { ram[address] = value; }

std::uint8_t load_byte(std::uint32_t address) { return ram[address]; }

void store_word(std::uint32_t address, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) {
        store_byte(address + static_cast<std::uint32_t>(i),
                   static_cast<std::uint8_t>(value >> (8 * i)));
    }
}

std::uint32_t load_word(std::uint32_t address) {
    std::uint32_t value = 0;
    for (int i = 0; i < 4; ++i) {
        value |= static_cast<std::uint32_t>(load_byte(address + static_cast<std::uint32_t>(i)))
                 << (8 * i);
    }
    return value;
}

void store_string(std::uint32_t address, const char* text) {
    const std::size_t n = std::strlen(text);
    for (std::size_t i = 0; i <= n; ++i) {
        store_byte(address + static_cast<std::uint32_t>(i), static_cast<std::uint8_t>(text[i]));
    }
}

std::int32_t hook_strncmp(std::uint32_t left, std::uint32_t right, std::uint32_t count) {
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::uint8_t a = load_byte(left + i);
        const std::uint8_t b = load_byte(right + i);
        if (a != b) {
            return static_cast<std::int32_t>(a) - static_cast<std::int32_t>(b);
        }
        if (a == 0u) {
            return 0;
        }
    }
    return 0;
}

std::int32_t hook_strcmp(std::uint32_t left, std::uint32_t right) {
    for (std::uint32_t i = 0;; ++i) {
        const std::uint8_t a = load_byte(left + i);
        const std::uint8_t b = load_byte(right + i);
        if (a != b) {
            return static_cast<std::int32_t>(a) - static_cast<std::int32_t>(b);
        }
        if (a == 0u) {
            return 0;
        }
    }
}

std::int32_t hook_strlen(std::uint32_t name) {
    std::int32_t n = 0;
    while (load_byte(name + static_cast<std::uint32_t>(n)) != 0u) {
        n += 1;
    }
    return n;
}

std::uint32_t hook_hash(std::uint32_t name) {
    return am3d::exe::intern_hash_80076508(name, load_byte, load_word);
}

std::uint32_t hook_id(std::uint32_t name) { return name; }

std::uint32_t hook_pair(std::uint32_t left, std::uint32_t right) { return left ^ right; }

const std::uint32_t kHashFactors[31] = {
    0x01e356e1u, 0x00030acbu, 0x004e5757u, 0x00064303u, 0x00001651u, 0x00000ea7u,
    0x000001afu, 0x000024ddu, 0x000098d3u, 0x000006afu, 0x00000029u, 0x000003cbu,
    0x0004dc1bu, 0x000006edu, 0x0000032bu, 0x001273a3u, 0x00000011u, 0x0000137fu,
    0x007848f1u, 0x01e5850fu, 0x00000003u, 0x01e356e1u, 0x00030ab7u, 0x004e5b3fu,
    0x000646ebu, 0x00000039u, 0x0000015fu, 0x00000597u, 0x00002609u, 0x000098d1u,
    0x00000459u,
};

void plant_factors() {
    for (int i = 0; i < 31; ++i) {
        store_word(am3d::exe::kInternHashTable + static_cast<std::uint32_t>(i) * 4u,
                   kHashFactors[i]);
    }
}

const am3d::exe::ScriptParse80039c44 kHooks{
    hook_hash,    hook_strncmp, hook_strcmp, hook_strlen, hook_id,     hook_id,
    hook_pair,    hook_id,      hook_pair,   hook_id,     load_byte,   store_byte,
    load_word,    store_word,
};

}

int main() {
    plant_factors();
    store_string(am3d::exe::kScriptAll, "all");
    store_string(am3d::exe::kScriptOn, "on_");
    store_string(am3d::exe::kScriptOff, "off_");
    store_string(am3d::exe::kScriptGo, "go_");
    store_string(am3d::exe::kScriptStop, "stop_");
    store_string(am3d::exe::kScriptDone, "done_");
    store_string(am3d::exe::kScriptHit, "hit_");
    store_string(am3d::exe::kScriptKilled, "killed_");
    store_string(am3d::exe::kScriptVisoff, "visoff_");
    store_string(am3d::exe::kScriptVison, "vison_");
    store_string(am3d::exe::kScriptGet, "get_");
    store_string(am3d::exe::kScriptDrop, "drop_");
    store_string(am3d::exe::kScriptAxed, "axed_");

    const std::uint32_t name = 0x80101000u;
    const std::uint32_t type = 0x80102000u;
    const std::uint32_t value = 0x80102004u;

    store_string(name, "all");
    if (am3d::exe::call_80039c44(name, type, value, kHooks) != 1u || load_word(type) != 8u ||
        load_word(value) != 0xffffffffu) {
        return 1;
    }

    store_string(name, "null");
    if (am3d::exe::call_80039c44(name, type, value, kHooks) != 1u || load_word(type) != 8u ||
        load_word(value) != 0xfffffffeu) {
        return 2;
    }

    store_string(name, "on_all");
    if (am3d::exe::call_80039c44(name, type, value, kHooks) != 1u || load_word(type) != 1u ||
        load_word(value) != 0xffffffffu) {
        return 3;
    }

    store_string(name, "foo");
    if (am3d::exe::call_80039c44(name, type, value, kHooks) != 1u || load_word(type) != 8u ||
        load_word(value) != name) {
        return 4;
    }
    return 0;
}
