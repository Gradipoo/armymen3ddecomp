// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80018c28.hpp"

#include <cstdint>
#include <map>

namespace {

std::map<std::uint32_t, std::uint8_t> ram;

void store_byte(std::uint32_t address, std::uint8_t value) { ram[address] = value; }

std::uint8_t load_byte(std::uint32_t address) { return ram[address]; }

void store_half(std::uint32_t address, std::uint16_t value) {
    store_byte(address, static_cast<std::uint8_t>(value));
    store_byte(address + 1u, static_cast<std::uint8_t>(value >> 8));
}

std::uint16_t load_half(std::uint32_t address) {
    return static_cast<std::uint16_t>(load_byte(address) | (load_byte(address + 1u) << 8));
}

std::int16_t load_half_signed(std::uint32_t address) {
    return static_cast<std::int16_t>(load_half(address));
}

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

const am3d::exe::GuestMem80018c28 kMem{
    load_word, store_word, load_half, load_half_signed};

}

int main() {
    if (am3d::exe::camera_split_y_80018c60(3u, 4u) != 4) {
        return 1;
    }
    if (am3d::exe::camera_split_y_80018c60(4u, 4u) != 3) {
        return 2;
    }

    const std::uint32_t cam = 0x80020000u;
    store_word(am3d::exe::kCameraModeWord, 3u);
    store_half(am3d::exe::kCameraPadHalf, 0u);
    store_word(cam + 8u, 0u);
    store_word(cam + 0x2cu, 0x11111111u);
    am3d::exe::call_80018c28(cam, kMem);
    if (load_word(cam + 0x2cu) != 0u) {
        return 3;
    }

    ram.clear();
    store_word(am3d::exe::kCameraModeWord, 3u);
    store_half(am3d::exe::kCameraPadHalf, 8u);
    store_word(cam + 8u, 0u);
    am3d::exe::call_80018c28(cam, kMem);
    if (load_word(cam + 0x2cu) != 0u || load_word(cam + 0x30u) != 0xc000u ||
        load_word(cam + 0x34u) != 0u || load_word(cam + 0x38u) != 0u) {
        return 4;
    }

    ram.clear();
    store_word(am3d::exe::kCameraModeWord, 3u);
    store_half(am3d::exe::kCameraPadHalf, 0x1000u);
    store_word(cam + 8u, 0u);
    store_word(cam + 0x38u, 0u);
    store_word(cam + 0x3cu, 0u);
    store_word(cam + 0x40u, 0u);
    am3d::exe::call_80018c28(cam, kMem);
    if (load_word(cam + 0x2cu) != 1u || load_word(cam + 0x3cu) != 0u ||
        load_word(cam + 0x40u) != 0x100u) {
        return 5;
    }
    return 0;
}
