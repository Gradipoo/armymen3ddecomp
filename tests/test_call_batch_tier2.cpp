// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80076020.hpp"
#include "call_80076164.hpp"
#include "call_8007630c.hpp"
#include "call_8007c25c.hpp"
#include "call_8007d2f0.hpp"
#include "call_8007fcf8.hpp"
#include "call_8007fd94.hpp"
#include "call_8007fdcc.hpp"
#include "call_8008ac7c.hpp"

#include <cstdint>
#include <map>

namespace {

std::map<std::uint32_t, std::uint8_t> bytes;

std::uint32_t load_word(std::uint32_t address) {
    std::uint32_t value = 0;
    for (int i = 0; i < 4; ++i) {
        value |= static_cast<std::uint32_t>(bytes[address + static_cast<std::uint32_t>(i)]) << (8 * i);
    }
    return value;
}

void store_word(std::uint32_t address, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) {
        bytes[address + static_cast<std::uint32_t>(i)] = static_cast<std::uint8_t>(value >> (8 * i));
    }
}

std::uint16_t load_half(std::uint32_t address) {
    return static_cast<std::uint16_t>(bytes[address] | (bytes[address + 1u] << 8));
}

void store_half(std::uint32_t address, std::uint16_t value) {
    bytes[address] = static_cast<std::uint8_t>(value);
    bytes[address + 1u] = static_cast<std::uint8_t>(value >> 8);
}

void store_byte(std::uint32_t address, std::uint8_t value) {
    bytes[address] = value;
}

int fail(int code) {
    return code;
}

struct DrawCall {
    std::uint32_t env;
    std::uint32_t x;
    std::uint32_t y;
    std::uint32_t w;
    std::uint32_t h;
    int count;
};

DrawCall disp_def;
DrawCall draw_def;
int put_disp_count;
int put_draw_count;

void set_def_disp_env(std::uint32_t env, std::uint32_t x, std::uint32_t y, std::uint32_t w, std::uint32_t h) {
    disp_def = {env, x, y, w, h, disp_def.count + 1};
}

void put_disp_env(std::uint32_t) {
    put_disp_count += 1;
}

void set_def_draw_env(std::uint32_t env, std::uint32_t x, std::uint32_t y, std::uint32_t w, std::uint32_t h) {
    draw_def = {env, x, y, w, h, draw_def.count + 1};
}

void put_draw_env(std::uint32_t) {
    put_draw_count += 1;
}

}

int main() {
    bytes.clear();
    store_word(0x800e15c0u, 30u);
    store_word(0x800e15c4u, 100u);
    am3d::exe::call_80076020(10u, 40u, 5u, 1u, load_word, store_word);
    if (load_word(0x800e15ccu) != 10u || load_word(0x800e15d0u) != 30u) {
        return fail(1);
    }
    if (load_word(0x800e15d4u) != 1u || load_word(0x800e15d8u) != 5u) {
        return fail(2);
    }

    store_word(0x800e15c0u, 1000u);
    store_word(0x800e15c4u, 1000u);
    am3d::exe::call_80076020(40u, 10u, 1u, 5u, load_word, store_word);
    if (load_word(0x800e15ccu) != 10u || load_word(0x800e15d0u) != 40u) {
        return fail(3);
    }
    if (load_word(0x800e15d4u) != 1u || load_word(0x800e15d8u) != 5u) {
        return fail(4);
    }

    bytes.clear();
    constexpr std::uint32_t kView = 0x800e15b0u;
    store_word(kView + 0x0cu, 0x1000u);
    store_word(0x1000u, 0u);
    store_word(kView + 0x04u, 0x2000u);
    store_word(kView + 0x10u, 320u);
    store_word(kView + 0x14u, 240u);
    store_word(0x1000u + 4u, 8u);
    store_word(0x1000u + 8u, 16u);
    store_word(kView + 0x18u, 3u);
    store_word(kView + 0x1cu, 2u);
    store_word(kView + 0x20u, 12u);
    store_word(kView + 0x24u, 3u);
    store_word(kView + 0x28u, 9u);
    store_word(0x2000u + 4u, 20u);
    store_word(0x2000u + 8u, 30u);
    disp_def = {};
    draw_def = {};
    put_disp_count = 0;
    put_draw_count = 0;
    am3d::exe::call_80076164(load_word, store_word, store_byte, set_def_disp_env, put_disp_env, set_def_draw_env,
                             put_draw_env);
    if (load_word(kView + 0x08u) != 0x1000u || load_word(kView + 0x0cu) != 0x2000u) {
        return fail(5);
    }
    if (bytes[kView + 0x3du] != 1u || disp_def.x != 8u || disp_def.y != 16u || disp_def.w != 320u || disp_def.h != 240u) {
        return fail(6);
    }
    if (draw_def.x != 22u || draw_def.y != 33u || draw_def.w != 10u || draw_def.h != 6u) {
        return fail(7);
    }
    if (put_disp_count != 1 || put_draw_count != 1) {
        return fail(8);
    }

    store_word(kView + 0x0cu, 0x1000u);
    store_word(0x1000u, 0x3000u);
    store_word(kView + 0x18u, 1u);
    store_word(0x3000u + 4u, 4u);
    store_word(0x3000u + 8u, 6u);
    am3d::exe::call_80076164(load_word, store_word, store_byte, set_def_disp_env, put_disp_env, set_def_draw_env,
                             put_draw_env);
    if (load_word(kView + 0x0cu) != 0x3000u || bytes[kView + 0x3du] != 0u) {
        return fail(9);
    }
    if (draw_def.x != 6u || draw_def.y != 9u) {
        return fail(10);
    }

    bytes.clear();
    store_word(kView + 0x0cu, 0x4000u);
    store_word(0x4000u, 0u);
    store_word(kView + 0x04u, 0x5000u);
    store_half(0x5000u + 4u, 7u);
    store_half(0x5000u + 8u, 9u);
    store_word(kView + 0x1cu, 3u);
    store_word(kView + 0x20u, 11u);
    store_word(kView + 0x24u, 4u);
    store_word(kView + 0x28u, 14u);
    store_word(0x1110u, 0xab000000u);
    store_word(0x2220u, 0xcd123456u);
    const std::uint32_t next_prim =
        am3d::exe::call_8007630c(0x1110u, 0x2220u, 0x010203u, load_word, store_word, load_half, store_half, store_byte);
    if (next_prim != 0x2230u || bytes[0x2223u] != 3u || bytes[0x2227u] != 2u) {
        return fail(11);
    }
    if (bytes[0x2224u] != 3u || bytes[0x2225u] != 2u || bytes[0x2226u] != 1u) {
        return fail(12);
    }
    if (load_half(0x2228u) != 10u || load_half(0x222au) != 13u || load_half(0x222cu) != 8u || load_half(0x222eu) != 10u) {
        return fail(13);
    }
    if (load_word(0x2220u) != 0x03000000u || load_word(0x1110u) != 0xab002220u) {
        return fail(14);
    }

    store_word(0x4000u, 0x6000u);
    store_half(0x6000u + 4u, 1u);
    store_half(0x6000u + 8u, 2u);
    store_word(0x3330u, 0u);
    store_word(0x4440u, 0xffffffffu);
    am3d::exe::call_8007630c(0x3330u, 0x4440u, 0u, load_word, store_word, load_half, store_half, store_byte);
    if (load_half(0x4448u) != 4u || load_word(0x4440u) != 0x03000000u || load_word(0x3330u) != 0x4440u) {
        return fail(15);
    }

    bytes.clear();
    store_word(0x800e18c4u, 9u);
    store_word(0x800e18c8u, 1u);
    store_word(0x800e18ccu, 2u);
    store_word(0x800e18d0u, 9u);
    am3d::exe::call_8007c25c(load_word, store_word);
    if (load_word(0x800e18bcu) != 11u || load_word(0x800e18c0u) != 13u || load_word(0x800e18c8u) != 2u) {
        return fail(16);
    }

    store_word(0x800e18c4u, 7u);
    store_word(0x800e18c8u, 4u);
    store_word(0x800e18ccu, 0xffffffffu);
    store_word(0x800e18d0u, 5u);
    am3d::exe::call_8007c25c(load_word, store_word);
    if (load_word(0x800e18bcu) != 3u || load_word(0x800e18c0u) != 2u || load_word(0x800e18c8u) != 0u) {
        return fail(17);
    }

    bytes.clear();
    store_word(0x800b5e3cu, 0x7000u);
    store_half(0x7010u, 0x1234u);
    if (am3d::exe::call_8007fcf8(0x10001u, load_word, load_half) != 0x1234u) {
        return fail(18);
    }
    if (am3d::exe::call_8007fcf8(3u, load_word, load_half) != 0u) {
        return fail(19);
    }

    store_half(0x7000u, 0x00ffu);
    if (am3d::exe::call_8007fd94(0u, load_word, store_half) != 1u || load_half(0x7000u) != 0u) {
        return fail(20);
    }
    store_half(0x7030u, 0x00ffu);
    if (am3d::exe::call_8007fd94(3u, load_word, store_half) != 0u || load_half(0x7030u) != 0x00ffu) {
        return fail(21);
    }

    bytes.clear();
    store_word(0x800b5e3cu, 0x7100u);
    store_word(0x800e1990u, 1u);
    store_half(0x7110u, 0xabcdu);
    am3d::exe::call_8007d2f0(0u, 0x55u, load_word, store_word, store_half);
    if (load_word(0x800e1944u) != 0x55u || load_half(0x7110u) != 0u) {
        return fail(22);
    }
    am3d::exe::call_8007d2f0(2u, 0x66u, load_word, store_word, store_half);
    if (load_word(0x800e1940u + 40u + 4u) != 0x66u || load_half(0x7110u) != 0u) {
        return fail(23);
    }
    store_word(0x800e1944u, 0u);
    am3d::exe::call_8007d2f0(4u, 0x77u, load_word, store_word, store_half);
    if (load_word(0x800e1944u) != 0u) {
        return fail(24);
    }

    if (am3d::exe::call_8007fdcc(5) != 5 || am3d::exe::call_8007fdcc(-5) != 5) {
        return fail(25);
    }
    if (am3d::exe::call_8007fdcc(static_cast<std::int32_t>(0x80000000u)) != static_cast<std::int32_t>(0x80000000u)) {
        return fail(26);
    }

    bytes.clear();
    if (am3d::exe::call_8008ac7c(0x8000u, 0u, 0u, 0xffffffffu, store_byte, store_word) != 0xe10009ffu) {
        return fail(27);
    }
    if (bytes[0x8003u] != 1u || load_word(0x8004u) != 0xe10009ffu) {
        return fail(28);
    }
    if (am3d::exe::call_8008ac7c(0x8000u, 1u, 2u, 0x1000u, store_byte, store_word) != 0xe1000600u) {
        return fail(29);
    }
    return 0;
}
