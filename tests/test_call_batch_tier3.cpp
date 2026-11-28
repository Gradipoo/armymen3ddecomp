// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8001a364.hpp"
#include "call_800361d0.hpp"
#include "call_80036214.hpp"
#include "call_80071f54.hpp"
#include "call_80032bec.hpp"
#include "call_80037d14.hpp"
#include "call_800380c0.hpp"
#include "call_8007d40c.hpp"
#include "call_8008012c.hpp"

#include <cstdint>
#include <map>

namespace {

std::map<std::uint32_t, std::uint8_t> bytes;
int loads;
int samples;
std::uint32_t sample_values[4];
int sample_index;

std::uint32_t sample_id(std::uint32_t id) {
    samples += 1;
    if (id != 3u) {
        return 0xffffffffu;
    }
    const std::uint32_t value = sample_values[sample_index];
    if (sample_index < 3) {
        sample_index += 1;
    }
    return value;
}

std::uint32_t load_word(std::uint32_t address) {
    loads += 1;
    std::uint32_t value = 0;
    for (int i = 0; i < 4; ++i) {
        value |= static_cast<std::uint32_t>(bytes[address + static_cast<std::uint32_t>(i)]) << (8 * i);
    }
    return value;
}

void store_word(std::uint32_t address, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) {
        bytes[address + static_cast<std::uint32_t>(i)] =
            static_cast<std::uint8_t>(value >> (8 * i));
    }
}

std::uint16_t load_half(std::uint32_t address) {
    return static_cast<std::uint16_t>(bytes[address] |
                                      (static_cast<std::uint16_t>(bytes[address + 1u]) << 8));
}

void store_half(std::uint32_t address, std::uint16_t value) {
    bytes[address] = static_cast<std::uint8_t>(value);
    bytes[address + 1u] = static_cast<std::uint8_t>(value >> 8);
}

std::int8_t load_byte(std::uint32_t address) {
    return static_cast<std::int8_t>(bytes[address]);
}

void put_half(std::uint32_t address, std::uint16_t value) {
    store_half(address, value);
}

void put_word(std::uint32_t address, std::uint32_t value) {
    store_word(address, value);
}

void store_byte(std::uint32_t address, std::uint8_t value) {
    bytes[address] = value;
}

int fail(int code) {
    return code;
}

std::uint32_t key_pool[2];
std::uint32_t payload_pool[3];
int key_index;
int payload_index;
int key_allocs;
int payload_allocs;

std::uint32_t alloc_key_node() {
    key_allocs += 1;
    return key_pool[key_index++];
}

std::uint32_t alloc_payload() {
    payload_allocs += 1;
    return payload_pool[payload_index++];
}

}

int main() {
    bytes.clear();
    const std::uint32_t src = 0x1000u;
    const std::uint32_t dest = 0x2000u;
    for (int i = 0; i < 17; ++i) {
        put_half(src + static_cast<std::uint32_t>(i * 2), static_cast<std::uint16_t>(0x100 + i));
    }
    put_half(dest + 160u + 32u, 0xeeeeu);
    am3d::exe::call_8001a364(dest, src, load_half, store_half);
    for (int i = 0; i < 16; ++i) {
        if (load_half(dest + 160u + static_cast<std::uint32_t>(i * 2)) !=
            static_cast<std::uint16_t>(0x100 + i)) {
            return fail(1);
        }
    }
    if (load_half(dest + 160u + 32u) != 0xeeeeu) {
        return fail(2);
    }

    bytes.clear();
    loads = 0;
    const std::uint32_t base = 0x3000u;
    put_word(base + 0x30u, 0u);
    am3d::exe::call_800361d0(base, load_word, store_word);
    if (loads != 2) {
        return fail(3);
    }
    put_word(base + 0x30u, 1u);
    put_word(base + 0x20u, 0x4000u);
    put_word(0x4000u + 0x78u, 0u);
    am3d::exe::call_800361d0(base, load_word, store_word);
    if (load_word(0x4000u + 0x78u) != 2u) {
        return fail(4);
    }
    put_word(base + 0x30u, 0u);
    put_word(base + 0x20u, 0x5000u);
    put_word(0x5000u + 0x78u, 9u);
    am3d::exe::call_80036214(base, load_word, store_word);
    if (load_word(0x5000u + 0x78u) != 9u) {
        return fail(5);
    }
    put_word(base + 0x30u, 1u);
    am3d::exe::call_80036214(base, load_word, store_word);
    if (load_word(0x5000u + 0x78u) != 1u) {
        return fail(6);
    }

    bytes.clear();
    const std::uint32_t clear_base = 0x80073508u;
    const std::uint32_t clear_bytes = 32u * 32u;
    for (std::uint32_t i = 0; i < clear_bytes + 4u; i += 4u) {
        put_word(clear_base + i, 0xffffffffu);
    }
    am3d::exe::call_80071f54(store_word);
    for (std::uint32_t i = 0; i < clear_bytes; i += 4u) {
        if (load_word(clear_base + i) != 0u) {
            return fail(7);
        }
    }
    if (load_word(clear_base + clear_bytes) != 0xffffffffu) {
        return fail(8);
    }

    bytes.clear();
    if (am3d::exe::call_8008012c(0u, load_byte) != 0) {
        return fail(9);
    }
    put_word(0x6000u, 0u);
    if (am3d::exe::call_8008012c(0x6000u, load_byte) != 0) {
        return fail(10);
    }
    bytes[0x6000u] = static_cast<std::uint8_t>('A');
    bytes[0x6001u] = 0u;
    if (am3d::exe::call_8008012c(0x6000u, load_byte) != 1) {
        return fail(11);
    }

    bytes.clear();
    loads = 0;
    samples = 0;
    am3d::exe::call_8007d40c(4u, load_word, sample_id);
    if (loads != 0 || samples != 0) {
        return fail(12);
    }
    put_word(0x800e197cu, 1u);
    am3d::exe::call_8007d40c(3u, load_word, sample_id);
    if (loads != 1 || samples != 0) {
        return fail(13);
    }
    put_word(0x800e197cu, 0u);
    sample_values[0] = 7u;
    sample_values[1] = 7u;
    sample_values[2] = 8u;
    sample_index = 0;
    loads = 0;
    am3d::exe::call_8007d40c(3u, load_word, sample_id);
    if (loads != 1 || samples != 3) {
        return fail(14);
    }

    bytes.clear();
    const std::uint32_t record = 0x7000u;
    const std::uint8_t patterns[][3] = {
        {0x00u, 0xffu, 0x00u},
        {0xffu, 0xffu, 0x00u},
        {0x00u, 0x00u, 0xffu},
        {0xffu, 0xffu, 0xffu},
        {0xffu, 0x00u, 0x00u},
    };
    for (std::uint32_t mode = 0; mode < 5u; ++mode) {
        bytes[record + 4u] = 0x11u;
        bytes[record + 5u] = 0x22u;
        bytes[record + 6u] = 0x33u;
        bytes[record + 7u] = 0x44u;
        am3d::exe::call_80032bec(record, mode, store_byte);
        for (int i = 0; i < 3; ++i) {
            if (bytes[record + 4u + static_cast<std::uint32_t>(i)] != patterns[mode][i]) {
                return fail(15);
            }
        }
        if (bytes[record + 7u] != 0x44u) {
            return fail(16);
        }
    }
    bytes[record + 4u] = 0x11u;
    am3d::exe::call_80032bec(record, 0x80000000u, store_byte);
    if (bytes[record + 4u] != 0xffu || bytes[record + 5u] != 0u || bytes[record + 6u] != 0u) {
        return fail(17);
    }

    bytes.clear();
    const std::uint32_t table = 0x800aa018u;
    const std::uint32_t head = 0x800abe98u;
    auto key_at = [&](std::uint32_t index) { return table + index * 20u; };
    auto next_at = [&](std::uint32_t index) { return key_at(index) + 16u; };
    auto put_node = [&](std::uint32_t index, std::uint32_t key, std::uint32_t next) {
        put_word(key_at(index), key);
        put_word(key_at(index) + 4u, 0xabcdu);
        put_word(next_at(index), next);
    };

    put_word(head, 0xffffffffu);
    put_word(head + 4u, 0x11111111u);
    put_node(4u, 9u, 0u);
    am3d::exe::call_80037d14(4u, load_word, store_word);
    if (load_word(head) != 4u || load_word(next_at(4u)) != 0xffffffffu) {
        return fail(18);
    }
    if (load_word(head + 4u) != 0x11111111u || load_word(key_at(4u) + 4u) != 0xabcdu) {
        return fail(19);
    }

    bytes.clear();
    put_word(head, 0u);
    put_node(0u, 10u, 0xffffffffu);
    put_node(1u, 5u, 0u);
    am3d::exe::call_80037d14(1u, load_word, store_word);
    if (load_word(head) != 1u || load_word(next_at(1u)) != 0u || load_word(next_at(0u)) != 0xffffffffu) {
        return fail(20);
    }

    bytes.clear();
    put_word(head, 0u);
    put_node(0u, 5u, 0xffffffffu);
    put_node(1u, 5u, 0u);
    am3d::exe::call_80037d14(1u, load_word, store_word);
    if (load_word(head) != 0u || load_word(next_at(0u)) != 1u || load_word(next_at(1u)) != 0xffffffffu) {
        return fail(21);
    }

    bytes.clear();
    put_word(head, 0u);
    put_node(0u, 1u, 1u);
    put_node(1u, 10u, 0xffffffffu);
    put_node(2u, 5u, 0u);
    am3d::exe::call_80037d14(2u, load_word, store_word);
    if (load_word(head) != 0u || load_word(next_at(0u)) != 2u || load_word(next_at(2u)) != 1u) {
        return fail(22);
    }
    if (load_word(next_at(1u)) != 0xffffffffu) {
        return fail(23);
    }

    bytes.clear();
    put_word(head, 0u);
    put_node(0u, 1u, 2u);
    put_node(2u, 3u, 0xffffffffu);
    put_node(1u, 4u, 0u);
    am3d::exe::call_80037d14(1u, load_word, store_word);
    if (load_word(head) != 0u || load_word(next_at(0u)) != 2u) {
        return fail(24);
    }
    if (load_word(next_at(2u)) != 1u || load_word(next_at(1u)) != 0xffffffffu) {
        return fail(25);
    }

    bytes.clear();
    put_word(head, 0u);
    put_node(0u, 5u, 0xffffffffu);
    put_node(1u, 0xffffffffu, 0u);
    am3d::exe::call_80037d14(1u, load_word, store_word);
    if (load_word(head) != 1u || load_word(next_at(1u)) != 0u || load_word(next_at(0u)) != 0xffffffffu) {
        return fail(26);
    }

    bytes.clear();
    key_pool[0] = 0x9000u;
    key_pool[1] = 0x9100u;
    payload_pool[0] = 0xa000u;
    payload_pool[1] = 0xa100u;
    payload_pool[2] = 0xa200u;
    key_index = 0;
    payload_index = 0;
    key_allocs = 0;
    payload_allocs = 0;
    const std::uint32_t slot = am3d::exe::call_800381b0_slot(3u);
    put_word(slot, 0x55555555u);
    am3d::exe::call_800380c0(3u, 0xfffffffeu, 1u, 2u, load_word, store_word, alloc_key_node,
                             alloc_payload);
    if (key_allocs != 0 || payload_allocs != 0 || load_word(slot) != 0x55555555u) {
        return fail(27);
    }

    bytes.clear();
    key_index = 0;
    payload_index = 0;
    key_allocs = 0;
    payload_allocs = 0;
    put_word(slot, 0u);
    am3d::exe::call_800380c0(3u, 7u, 0x11u, 0x22u, load_word, store_word, alloc_key_node,
                             alloc_payload);
    if (key_allocs != 1 || payload_allocs != 1 || load_word(slot) != 0x9000u) {
        return fail(28);
    }
    if (load_word(0x9000u) != 7u || load_word(0x9004u) != 0xa000u || load_word(0x9008u) != 0u) {
        return fail(29);
    }
    if (load_word(0xa000u) != 0x11u || load_word(0xa004u) != 0x22u || load_word(0xa008u) != 0u) {
        return fail(30);
    }

    bytes.clear();
    key_index = 0;
    payload_index = 1;
    key_allocs = 0;
    payload_allocs = 0;
    put_word(slot, 0x9000u);
    put_word(0x9000u, 7u);
    put_word(0x9004u, 0xa000u);
    put_word(0x9008u, 0u);
    put_word(0xa000u, 0x11u);
    put_word(0xa004u, 0x22u);
    put_word(0xa008u, 0u);
    am3d::exe::call_800380c0(3u, 7u, 0x33u, 0x44u, load_word, store_word, alloc_key_node,
                             alloc_payload);
    if (key_allocs != 0 || payload_allocs != 1 || load_word(slot) != 0x9000u) {
        return fail(31);
    }
    if (load_word(0x9004u) != 0xa100u || load_word(0xa108u) != 0xa000u) {
        return fail(32);
    }
    if (load_word(0xa100u) != 0x33u || load_word(0xa104u) != 0x44u || load_word(0xa000u) != 0x11u) {
        return fail(33);
    }

    bytes.clear();
    key_index = 0;
    payload_index = 0;
    key_allocs = 0;
    payload_allocs = 0;
    put_word(slot, 0x9200u);
    put_word(0x9200u, 1u);
    put_word(0x9204u, 0u);
    put_word(0x9208u, 0x9300u);
    put_word(0x9300u, 4u);
    put_word(0x9304u, 0u);
    put_word(0x9308u, 0u);
    am3d::exe::call_800380c0(3u, 9u, 0x55u, 0x66u, load_word, store_word, alloc_key_node,
                             alloc_payload);
    if (key_allocs != 1 || payload_allocs != 1 || load_word(slot) != 0x9000u) {
        return fail(34);
    }
    if (load_word(0x9000u) != 9u || load_word(0x9008u) != 0x9200u || load_word(0x9200u) != 1u) {
        return fail(35);
    }
    if (load_word(0x9004u) != 0xa000u || load_word(0xa000u) != 0x55u || load_word(0xa004u) != 0x66u) {
        return fail(36);
    }
    if (load_word(0x9300u) != 4u || load_word(0x9204u) != 0u) {
        return fail(37);
    }
    return 0;
}
