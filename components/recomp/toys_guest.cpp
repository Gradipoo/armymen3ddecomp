// SPDX-License-Identifier: GPL-3.0-or-later
// The toy mods in the running game, see docs/research/re/toy-kit.md and
// docs/mods/toy-kit.md. The rules are in toys.cpp. This file makes the
// toys' objects and moves them through the game's own functions. It reads
// guest state only, so both peers of an online match do the same.
#include "cd_track.hpp"
#include "cpu.h"
#include "runtime_internal.hpp"
#include "toys.hpp"

#include <array>
#include <cstdio>
#include <vector>

namespace am3d::recomp::detail {
namespace {

constexpr uint32_t level_setup = 0x8002b31cu;  // first call of a level load
constexpr uint32_t sarge_input = 0x80043d18u;  // copies the pad record into a sarge
constexpr uint32_t camera_tick = 0x80018c28u;  // once a player each update
constexpr uint32_t largest_free = 0x80077194u; // the heap's largest free block
constexpr uint32_t largest_free_return = 0x800262d0u;  // the level load sizes the primitive buffer
constexpr uint32_t clock = 0x800e196cu;        // milliseconds, FUN_8007d234(2)
constexpr uint32_t mode_word = 0x8009f820u;    // 4 in a two-player match
constexpr uint32_t model_table = 0x800ae9f0u;  // the level's model descriptors by id
constexpr uint32_t allocate = 0x8001b238u;     // the game's malloc, stops on failure
constexpr uint32_t place_object = 0x8004ffc8u; // PLACEOBJECT
constexpr uint32_t set_centre = 0x80030680u;   // bounding centre from the position
constexpr uint32_t blast = 0x8003d4f0u;
constexpr uint32_t weapon_slot6 = 0x800acfd8u + 6u * 32u;  // explosives
constexpr uint32_t blast_margin = 0x8009f0f0u;
// Bytes left free when the level load sizes its primitive buffer, which
// takes every free byte (see toy-kit.md). The toys' objects come from it.
constexpr uint32_t heap_reserve = 6144u;

struct Toy {
    uint32_t object = 0;
    uint32_t model = 0;  // descriptor shown, 0 when hidden
};

struct Packs {
    bool read = false;
    const ToyPack* stampede = nullptr;
    StampedeSettings stampede_settings;
};

struct Level {
    bool spawned = false;
    uint32_t last_update = 0;
    ToyRandom random;
    ToySpots spots;
    std::array<uint32_t, 2> sarges{};
    // Slipper Stampede.
    StampedeState stampede;
    std::array<Toy, 3> feet{};
    std::array<Toy, 3> shadows{};
    std::array<int32_t, 3> ground{};
};

Packs packs;
Level level;

const Packs& toy_packs() {
    if (!packs.read) {
        packs.read = true;
        for (const auto& pack : cd_toy_packs()) {
            if (pack.name == "STAMPEDE") {
                packs.stampede = &pack;
                packs.stampede_settings = stampede_settings(parse_toy_settings(pack.settings));
                std::fprintf(stderr, "toys: Slipper Stampede is on\n");
            }
        }
    }
    return packs;
}

bool any_toy() {
    const Packs& p = toy_packs();
    return p.stampede != nullptr;
}

// Runs a guest function with up to four arguments. Keeps the caller's
// argument registers and return address. Returns v0.
uint32_t call(CPU* c, uint32_t function, uint32_t a0, uint32_t a1 = 0, uint32_t a2 = 0, uint32_t a3 = 0) {
    const uint32_t saved[4] = {c->r[4], c->r[5], c->r[6], c->r[7]};
    const uint32_t ra = c->r[31];
    c->r[4] = a0;
    c->r[5] = a1;
    c->r[6] = a2;
    c->r[7] = a3;
    guest_call(c, function);
    const uint32_t result = c->r[2];
    for (int i = 0; i < 4; ++i) c->r[4 + i] = saved[i];
    c->r[31] = ra;
    return result;
}

uint32_t descriptor(const ToyPack* pack, const char* model) {
    const uint32_t slot = pack ? pack->slot(model) : 0u;
    const uint32_t table = guest_word(model_table);
    return slot && table ? guest_word(table + slot * 4u) : 0u;
}

// A new object built as the level load builds its flags (FUN_8004a640):
// FUN_8002fb9c and FUN_80010c7c under their method tables, then the item
// table 0x800c2634 and its model setter, the function at 0x800c26e8 with
// the offset at 0x800c26e4. It is hidden (descriptor 0) and not placed.
uint32_t spawn(CPU* c, uint32_t model) {
    constexpr uint32_t base_table = 0x800c005cu, plain_table = 0x800be768u, item_table = 0x800c2634u;
    if (model == 0u) return 0u;
    const uint32_t object = call(c, allocate, 0x78u);
    if (object == 0u) return 0u;
    am3d_sw(c, object + 0x68u, base_table);
    call(c, 0x8002fb9cu, object);
    am3d_sw(c, object + 0x68u, plain_table);
    call(c, 0x80010c7cu, object);
    am3d_sw(c, object + 0x68u, item_table);
    const int32_t offset = int16_t(guest_word(0x800c26e4u) & 0xffffu);
    call(c, guest_word(0x800c26e8u), object + uint32_t(offset), model);
    am3d_sw(c, object, 0u);
    return object;
}

// PLACEOBJECT with coordinates: half words in units of 32 on the stack.
// Sets the object on the ground and links its collision cell.
void place(CPU* c, uint32_t object, int32_t x, int32_t y) {
    if (object == 0u) return;
    const uint32_t sp = c->r[29];
    c->r[29] = sp - 32u;
    am3d_sh(c, c->r[29] + 24u, uint32_t(x >> 5) & 0xffffu);
    am3d_sh(c, c->r[29] + 26u, uint32_t(y >> 5) & 0xffffu);
    call(c, place_object, object, c->r[29] + 24u, 0u);
    c->r[29] = sp;
}

void lift(CPU* c, uint32_t object, int32_t height) {
    if (object == 0u) return;
    am3d_sw(c, object + 32u, uint32_t(height));
    call(c, set_centre, object);
}

void show(CPU* c, Toy& toy, uint32_t model) {
    if (toy.object == 0u || toy.model == model) return;
    toy.model = model;
    am3d_sw(c, toy.object, model);
    if (model) call(c, set_centre, toy.object);
}

void hide(CPU* c, Toy& toy) { show(c, toy, 0u); }

// A turn about the up axis, 4096 to the circle, in the matrix at +4.
void turn(CPU* c, uint32_t object, int32_t heading) {
    static const auto table = [] {
        std::array<int16_t, 64> sines{};
        // sin(k * 2pi / 256) * 4096 for k < 64, a quarter turn.
        const int16_t values[64] = {0,    101,  201,  301,  401,  501,  601,  700,  799,  897,  995,  1092, 1189,
                                    1285, 1380, 1474, 1567, 1660, 1751, 1842, 1931, 2019, 2106, 2191, 2276, 2359,
                                    2440, 2520, 2598, 2675, 2751, 2824, 2896, 2967, 3035, 3102, 3166, 3229, 3290,
                                    3349, 3406, 3461, 3513, 3564, 3612, 3659, 3703, 3745, 3784, 3822, 3857, 3889,
                                    3920, 3948, 3973, 3996, 4017, 4036, 4052, 4065, 4076, 4085, 4091, 4095};
        for (int i = 0; i < 64; ++i) sines[i] = values[i];
        return sines;
    }();
    const auto sine = [&](int32_t angle) -> int32_t {
        const int32_t k = ((angle % 4096) + 4096) % 4096 / 16;  // 0 to 255
        if (k < 64) return table[k];
        if (k < 128) return k == 64 ? 4096 : table[128 - k];
        if (k < 192) return -int32_t(k == 128 ? 0 : table[k - 128]);
        return k == 192 ? -4096 : -table[256 - k];
    };
    const int32_t s = sine(heading), co = sine(heading + 1024);
    const int32_t m[9] = {co, -s, 0, s, co, 0, 0, 0, 4096};
    for (int i = 0; i < 9; ++i) am3d_sh(c, object + 4u + 2u * uint32_t(i), uint32_t(m[i]) & 0xffffu);
}

// The explosives blast at the object, with this damage and reach for
// the call, as the Big Shoe and EXPLODE run it. A blast whose cell box
// reaches cell (0,0) is skipped (mod-explode.md).
void blast_at(CPU* c, uint32_t object, int32_t damage, int32_t radius) {
    constexpr int32_t grid_cell = 8192;
    if (object == 0u) return;
    const int32_t reach = radius + int32_t(guest_word(blast_margin));
    const int32_t x = int32_t(guest_word(object + 24u));
    const int32_t y = int32_t(guest_word(object + 28u));
    if (x - reach < grid_cell && y - reach < grid_cell) return;
    const uint32_t old_damage = guest_word(weapon_slot6 + 4u);
    const uint32_t old_radius = guest_word(weapon_slot6 + 8u);
    const uint32_t weapon = guest_word(object + 152u) & 0xffffu;
    am3d_sw(c, weapon_slot6 + 4u, uint32_t(damage));
    am3d_sw(c, weapon_slot6 + 8u, uint32_t(radius));
    am3d_sh(c, object + 152u, 6u);
    call(c, blast, object);
    am3d_sh(c, object + 152u, weapon);
    am3d_sw(c, weapon_slot6 + 4u, old_damage);
    am3d_sw(c, weapon_slot6 + 8u, old_radius);
}

// Slipper Stampede.
const char* const shadow_models[4] = {"SHADOW1", "SHADOW2", "SHADOW3", "SHADOW4"};
const char* const foot_models[2] = {"SLIPPER", "SNEAKER"};

void spawn_stampede(CPU* c) {
    const ToyPack* pack = packs.stampede;
    for (std::size_t i = 0; i < level.feet.size(); ++i) {
        level.feet[i].object = spawn(c, descriptor(pack, foot_models[0]));
        level.shadows[i].object = spawn(c, descriptor(pack, shadow_models[0]));
    }
}

void update_stampede(CPU* c, uint32_t now) {
    const ToyPack* pack = packs.stampede;
    std::array<ToyPoint, 2> targets{};
    int count = 0;
    for (const uint32_t sarge : level.sarges)
        if (sarge) targets[std::size_t(count++)] = {int32_t(guest_word(sarge + 24u)), int32_t(guest_word(sarge + 28u))};
    std::array<StompChange, 3> changes{};
    stampede_update(level.stampede, packs.stampede_settings, now, targets.data(), count, level.random, changes);
    for (std::size_t i = 0; i < changes.size(); ++i) {
        const Stomp& stomp = level.stampede.stomps[i];
        const StompChange& change = changes[i];
        Toy& foot = level.feet[i];
        Toy& shadow = level.shadows[i];
        if (change.began) {
            place(c, shadow.object, stomp.at.x, stomp.at.y);
            place(c, foot.object, stomp.at.x, stomp.at.y);
            level.ground[i] = int32_t(guest_word(foot.object + 32u));
            turn(c, foot.object, stomp.heading);
            turn(c, shadow.object, stomp.heading);
            std::fprintf(stderr, "toys: stomp %zu at (%d,%d) at %u ms\n", i, stomp.at.x, stomp.at.y, now);
        }
        if (stomp.phase == StompPhase::idle && !change.gone) continue;
        if (change.gone) {
            hide(c, foot);
            hide(c, shadow);
            continue;
        }
        const int size = std::min(3, change.shadow * 4 / 4097);
        show(c, shadow, descriptor(pack, shadow_models[size]));
        if (stomp.phase != StompPhase::warning) show(c, foot, descriptor(pack, foot_models[stomp.kind]));
        lift(c, foot.object, level.ground[i] + change.height);
        if (change.blast) blast_at(c, foot.object, packs.stampede_settings.damage, packs.stampede_settings.radius);
    }
}

void update(CPU* c) {
    const uint32_t now = guest_word(clock);
    if (now == level.last_update) return;
    level.last_update = now;
    if (!level.spawned) {
        level.spawned = true;
        level.random.state ^= now * 2654435761u;
        if (packs.stampede) spawn_stampede(c);
    }
    if (packs.stampede) update_stampede(c, now);
}

}  // namespace

bool toys_dispatch(CPU* c, uint32_t addr) {
    if (addr != level_setup && addr != sarge_input && addr != camera_tick && addr != largest_free) return false;
    if (!any_toy()) return false;
    if (addr == level_setup) {
        level = Level{};
        return false;
    }
    if (addr == largest_free) {
        if (c->r[31] != largest_free_return) return false;
        const uint32_t ra = c->r[31];
        guest_call(c, addr);
        c->r[31] = ra;
        if (c->r[2] > 4u * heap_reserve) c->r[2] -= heap_reserve;
        return true;
    }
    if (guest_word(mode_word) != 4u) return false;
    if (addr == sarge_input) {
        const uint32_t sarge = c->r[4];
        const uint32_t player = guest_word(sarge + 0x1ccu);
        if (player < level.sarges.size()) {
            level.sarges[player] = sarge;
            level.spots.note({int32_t(guest_word(sarge + 24u)), int32_t(guest_word(sarge + 28u))}, guest_word(clock));
        }
        return false;
    }
    update(c);
    return false;
}

}  // namespace am3d::recomp::detail
