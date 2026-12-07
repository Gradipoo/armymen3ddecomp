// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80028838.hpp"
#include "call_80028868.hpp"
#include "call_800288f8.hpp"
#include "call_8006444c.hpp"
#include "call_80064464.hpp"
#include "call_8007a7c4.hpp"
#include "call_8007afa0.hpp"
#include "call_8007e124.hpp"
#include "call_8007fd60.hpp"
#include "call_8008031c.hpp"
#include "call_80081e24.hpp"
#include "call_80081fcc.hpp"
#include "call_80082efc.hpp"
#include "call_800879cc.hpp"
#include "call_80093aa4.hpp"
#include "call_80094104.hpp"

#include <cstdint>
#include <map>
#include <vector>

namespace {

std::map<std::uint32_t, std::uint32_t> words;
std::map<std::uint32_t, std::uint8_t> bytes;

std::uint32_t load_word(std::uint32_t address) {
    return words.at(address);
}

void store_word(std::uint32_t address, std::uint32_t value) {
    words[address] = value;
}

void store_half(std::uint32_t address, std::uint32_t value) {
    words[address] = value & 0xffffu;
}

void store_byte(std::uint32_t address, std::uint32_t value) {
    bytes[address] = static_cast<std::uint8_t>(value);
}

std::uint32_t load_local(const std::uint8_t* address) {
    return static_cast<std::uint32_t>(address[0]) |
           (static_cast<std::uint32_t>(address[1]) << 8) |
           (static_cast<std::uint32_t>(address[2]) << 16) |
           (static_cast<std::uint32_t>(address[3]) << 24);
}

void store_local(std::uint8_t* address, std::uint32_t value) {
    address[0] = static_cast<std::uint8_t>(value);
    address[1] = static_cast<std::uint8_t>(value >> 8);
    address[2] = static_cast<std::uint8_t>(value >> 16);
    address[3] = static_cast<std::uint8_t>(value >> 24);
}

void mul_matrix0(std::uint8_t*, std::uint8_t*, std::uint8_t* out) {
    store_local(out + 0x14, 10u);
    store_local(out + 0x18, 20u);
    store_local(out + 0x1c, 30u);
}

void apply_matrix_lv(std::uint8_t*, std::uint8_t*, std::uint8_t* out_vector) {
    store_local(out_vector + 0, 1u);
    store_local(out_vector + 4, 2u);
    store_local(out_vector + 8, 3u);
}

std::uint32_t seen_format = 0;
std::uint32_t seen_args[3] = {};

std::int32_t prnt(std::int32_t channel, std::uint32_t format, std::uint32_t* args) {
    if (channel != 1) {
        return -1;
    }
    seen_format = format;
    seen_args[0] = args[0];
    seen_args[1] = args[1];
    seen_args[2] = args[2];
    return 9;
}

std::uint32_t voice_mode = 0;
std::uint32_t voice_flag = 0;

std::uint32_t spu_set_any_voice(std::uint32_t, std::uint32_t, std::uint32_t mode,
                                std::uint32_t flag) {
    voice_mode = mode;
    voice_flag = flag;
    return 4u;
}

int voice_attr_calls = 0;
std::uint32_t keyed_voice = 0;

void spu_set_voice_attr(const std::uint8_t*) {
    voice_attr_calls += 1;
}

std::uint32_t spu_set_key(std::uint32_t on, std::uint32_t voice) {
    if (on != 1u) {
        return 0u;
    }
    keyed_voice = voice;
    return 6u;
}

}

int main() {
    words.clear();
    am3d::exe::call_80028838(store_word);
    if (words[0x800d268cu] != 0u || words[0x800d2690u] != 0u) {
        return 1;
    }

    am3d::exe::call_80028868(0x1111u, 0x2222u, store_half);
    if (words[0x800d25ecu] != 0x1111u || words[0x800d25eeu] != 0x2222u) {
        return 2;
    }

    am3d::exe::call_800288f8(0xaaaabbbbu, 0xccccddddu, store_word);
    if (words[0x800d26a0u] != 0xaaaabbbbu || words[0x800d26a4u] != 0xccccddddu) {
        return 3;
    }

    std::vector<std::uint8_t> record(24, 0);
    store_local(record.data() + 8, 0x01020304u);
    store_local(record.data() + 20, 0x0a0b0c0du);
    if (am3d::exe::call_8006444c(record.data()) != 0x01020304u) {
        return 4;
    }
    if (am3d::exe::call_80064464(record.data()) != 0x0a0b0c0du) {
        return 5;
    }

    std::vector<std::uint8_t> matrix(32, 0xff);
    am3d::exe::call_8007a7c4(matrix.data());
    if (matrix[0] != 0x00 || matrix[1] != 0x10 || matrix[8] != 0x00 || matrix[9] != 0x10 ||
        matrix[16] != 0x00 || matrix[17] != 0x10 || load_local(matrix.data() + 0x14) != 0u ||
        load_local(matrix.data() + 0x1c) != 0u) {
        return 6;
    }

    std::vector<std::uint8_t> left(32, 0);
    std::vector<std::uint8_t> right(32, 0);
    std::vector<std::uint8_t> out(32, 0);
    store_local(left.data() + 0x14, 100u);
    store_local(left.data() + 0x18, 200u);
    store_local(left.data() + 0x1c, 300u);
    am3d::exe::call_8007afa0(left.data(), right.data(), out.data(), mul_matrix0, apply_matrix_lv);
    if (load_local(out.data() + 0x14) != 101u || load_local(out.data() + 0x18) != 202u ||
        load_local(out.data() + 0x1c) != 303u) {
        return 7;
    }

    if (am3d::exe::call_8007e124(0x55u) != 0x55u) {
        return 8;
    }

    words[0x800b5e38u] = 0x1000u;
    words[0x1000u + 4u] = 0xffu;
    words[0x800b5e40u + 4u] = 0x0fu;
    if (am3d::exe::call_8007fd60(1u, load_word, store_word) != 1u || words[0x1004u] != 0xf0u) {
        return 9;
    }

    if (am3d::exe::call_8008031c(0x41u, 2u, 3u, 4u, prnt) != 9 || seen_format != 0x41u ||
        seen_args[0] != 2u || seen_args[2] != 4u) {
        return 10;
    }

    const std::uint8_t position[3] = {0x00, 0x02, 0x00};
    if (am3d::exe::call_80081fcc(position) != 0u) {
        return 11;
    }
    const std::uint8_t origin[3] = {0x00, 0x00, 0x00};
    if (am3d::exe::call_80081fcc(origin) != 0u - 150u) {
        return 12;
    }

    words[0x800b6274u] = 0x2000u;
    words[0x800b6278u] = 0x2001u;
    words[0x800b627cu] = 0x2002u;
    words[0x800b6280u] = 0x2003u;
    const std::uint8_t volume[4] = {0x11, 0x22, 0x33, 0x44};
    if (am3d::exe::call_80082efc(volume, load_word, store_byte) != 0u) {
        return 13;
    }
    if (bytes[0x2000u] != 3u || bytes[0x2001u] != 0x33u || bytes[0x2002u] != 0x44u ||
        bytes[0x2003u] != 0x20u) {
        return 14;
    }
    if (am3d::exe::call_80081e24(volume, load_word, store_byte) != 1u) {
        return 15;
    }

    if (am3d::exe::call_800879cc(0x7ffu, 0x7ffu) != 0xe53fffffu) {
        return 16;
    }

    if (am3d::exe::call_80093aa4(1u, 2u, spu_set_any_voice) != 4u || voice_mode != 0xccu ||
        voice_flag != 0xcdu) {
        return 17;
    }

    std::uint8_t attr[4] = {0x34, 0x12, 0x00, 0x00};
    if (am3d::exe::call_80094104(attr, spu_set_voice_attr, spu_set_key) != 6u ||
        voice_attr_calls != 1 || keyed_voice != 0x1234u) {
        return 18;
    }
    return 0;
}
