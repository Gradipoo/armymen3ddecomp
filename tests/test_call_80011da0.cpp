// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80011da0.hpp"

#include <cstdint>
#include <map>

namespace {

const am3d::exe::AnimFrame80011da0 kWalk[] = {
    {-56, 54, 0, 66},
    {14, 294, 0, 66},
    {0, 297, 0, 99},
    {3, 408, 0, 99},
    {0, 213, 0, 99},
    {0, 312, 0, 99},
    {6, 381, 0, 99},
    {-9, 285, 0, 99},
    {36, 156, 0, 99},
};

int fail(const am3d::exe::Play80011da0& play, int index, int time, unsigned x, unsigned y) {
    if (play.index != index || play.time != time || play.x != x || play.y != y || play.z != 0) {
        return 1;
    }
    return 0;
}

std::map<std::uint32_t, std::uint8_t> ram;

std::uint8_t load_byte(std::uint32_t address) { return ram[address]; }

void store_byte(std::uint32_t address, std::uint8_t value) { ram[address] = value; }

std::uint16_t load_half(std::uint32_t address) {
    return static_cast<std::uint16_t>(load_byte(address) | (load_byte(address + 1u) << 8));
}

void store_half(std::uint32_t address, std::uint16_t value) {
    store_byte(address, static_cast<std::uint8_t>(value));
    store_byte(address + 1u, static_cast<std::uint8_t>(value >> 8));
}

std::uint32_t load_word(std::uint32_t address) {
    std::uint32_t value = 0;
    for (int i = 0; i < 4; ++i) {
        value |= static_cast<std::uint32_t>(load_byte(address + static_cast<std::uint32_t>(i)))
                 << (8 * i);
    }
    return value;
}

void store_word(std::uint32_t address, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) {
        store_byte(address + static_cast<std::uint32_t>(i),
                   static_cast<std::uint8_t>(value >> (8 * i)));
    }
}

std::int8_t load_byte_signed(std::uint32_t address) {
    return static_cast<std::int8_t>(load_byte(address));
}

void plant_anim() {
    ram.clear();
    const std::uint32_t obj = 0x80020000u;
    store_word(obj, 0x80021000u);
    store_word(0x80021000u, 0x80022000u);
    store_word(0x80022028u, 0x80023000u);
    store_word(0x80023004u, 0u);
    store_byte(0x8002300cu, 10u);
    store_word(0x8002301cu, 0x80024000u);
    store_word(0x80023020u, 0x80025000u);
    store_half(0x80024000u, 66u);
    store_half(0x80024002u, 66u);
    store_half(0x80024004u, 99u);
    store_half(0x80025000u, static_cast<std::uint16_t>(-56));
    store_half(0x80025002u, 54u);
    store_half(0x80025004u, 0u);
    store_half(0x80025008u, 14u);
    store_half(0x8002500au, 294u);
    store_word(am3d::exe::kAnimBudget8009f874, 0x32u);
}

const am3d::exe::GuestMem80011da0 kMem{
    load_word, store_word, load_half, store_half, load_byte, load_byte_signed, store_byte};

}

int main() {
    am3d::exe::Play80011da0 play =
        am3d::exe::call_80011da0(kWalk, 10, 0, 0, 0x32);
    if (fail(play, 0, 50, 0xffd5u, 40u)) {
        return 1;
    }
    play = am3d::exe::call_80011da0(kWalk, 10, play.index, play.time, 0x32);
    if (fail(play, 1, 34, 0xfff9u, 164u)) {
        return 2;
    }
    play = am3d::exe::call_80011da0(kWalk, 10, play.index, play.time, 0x32);
    if (fail(play, 2, 18, 6u, 195u)) {
        return 3;
    }
    play = am3d::exe::call_80011da0(kWalk, 10, 7, 50, 49, 1, 7, 2);
    if (fail(play, 2, 0, 0xfffbu, 141u)) {
        return 4;
    }
    play = am3d::exe::call_80011da0(kWalk, 10, 7, 89, 0x32, 1, 7, 2);
    if (fail(play, 2, 40, 0xffffu, 147u)) {
        return 5;
    }

    plant_anim();
    am3d::exe::anim_object_80011da0(0x80020000u, kMem);
    if (load_byte_signed(0x8002001fu) != 0 || load_half(0x8002001cu) != 50u ||
        load_half(0x80020014u) != 0xffd5u || load_half(0x80020016u) != 40u) {
        return 6;
    }

    plant_anim();
    store_word(am3d::exe::kAnimBudget8009f874, 50u);
    store_byte(0x8002001fu, 1u);
    store_half(0x8002001cu, 50u);
    store_byte(0x80020020u, 1u);
    am3d::exe::anim_object_80011da0(0x80020000u, kMem);
    if (load_byte_signed(0x8002001fu) != 0 || load_half(0x8002001cu) != 65u ||
        (load_byte(0x80020020u) & 1u) == 0u) {
        return 7;
    }

    ram.clear();
    store_word(0x80020000u, 0x80021000u);
    store_word(0x80021000u, 0x80022000u);
    store_word(0x80022028u, 0u);
    am3d::exe::anim_object_80011da0(0x80020000u, kMem);
    if (load_half(0x80020014u) != 0u || load_half(0x80020016u) != 0u ||
        load_half(0x80020018u) != 0u) {
        return 8;
    }
    return 0;
}
