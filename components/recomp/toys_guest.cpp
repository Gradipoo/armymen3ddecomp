// SPDX-License-Identifier: GPL-3.0-or-later
// The toy mods in the running game, see docs/research/re/toy-kit.md and
// docs/mods/toy-kit.md. The rules are in toys.cpp. This file makes the
// toys' objects and moves them through the game's own functions. It reads
// guest state only, so both peers of an online match do the same.
#include "cd_track.hpp"
#include "cpu.h"
#include "runtime_internal.hpp"
#include "toys.hpp"

#include <algorithm>
#include <array>
#include <climits>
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
    uint32_t base = 0;   // the descriptor it was made with
};

struct Packs {
    bool read = false;
    const ToyPack* stampede = nullptr;
    StampedeSettings stampede_settings;
    const ToyPack* bowling = nullptr;
    BowlingSettings bowling_settings;
    const ToyPack* lava = nullptr;
    LavaSettings lava_settings;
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
    // Bowling Ball.
    BowlingState bowling;
    Toy ball, pin, lane;
    int32_t ball_ground = 0;
    // Lava.
    LavaState lava;
    std::array<Toy, lava_patches> patches{};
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
            } else if (pack.name == "BOWLING") {
                packs.bowling = &pack;
                packs.bowling_settings = bowling_settings(parse_toy_settings(pack.settings));
                std::fprintf(stderr, "toys: Bowling Ball is on\n");
            } else if (pack.name == "LAVA") {
                packs.lava = &pack;
                packs.lava_settings = lava_settings(parse_toy_settings(pack.settings));
                std::fprintf(stderr, "toys: Lava is on\n");
            }
        }
    }
    return packs;
}

bool any_toy() {
    const Packs& p = toy_packs();
    return p.stampede != nullptr || p.bowling != nullptr || p.lava != nullptr;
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

Toy make_toy(CPU* c, uint32_t model) {
    Toy toy;
    toy.object = spawn(c, model);
    toy.base = model;
    return toy;
}

// PLACEOBJECT with coordinates: half words in units of 32 on the stack.
// Sets the object on the ground and links its collision cell. Method
// +0xac, FUN_80031854, finds the ground only for an object with a model,
// so a hidden toy borrows its own for the call.
void place(CPU* c, const Toy& toy, int32_t x, int32_t y) {
    const uint32_t object = toy.object;
    if (object == 0u) return;
    if (toy.model == 0u) am3d_sw(c, object, toy.base);
    const uint32_t sp = c->r[29];
    c->r[29] = sp - 32u;
    am3d_sh(c, c->r[29] + 24u, uint32_t(x >> 5) & 0xffffu);
    am3d_sh(c, c->r[29] + 26u, uint32_t(y >> 5) & 0xffffu);
    call(c, place_object, object, c->r[29] + 24u, 0u);
    c->r[29] = sp;
    if (toy.model == 0u) am3d_sw(c, object, 0u);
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

// The matrix at +4: 3 by 3 int16, 4096 to one, rows in order.
void set_matrix(CPU* c, uint32_t object, const int32_t (&m)[9]) {
    for (int i = 0; i < 9; ++i) am3d_sh(c, object + 4u + 2u * uint32_t(i), uint32_t(m[i]) & 0xffffu);
}

// Faces the model's +y along heading (4096 to the circle, 0 is +y, 1024
// is +x), then rolls it forward by roll about its own x axis.
void turn(CPU* c, uint32_t object, int32_t heading, int32_t roll = 0) {
    if (object == 0u) return;
    const int32_t s = toy_sine(heading), co = toy_cosine(heading);
    const int32_t rs = toy_sine(roll), rc = toy_cosine(roll);
    // Rz(heading) * Rx(roll).
    const int32_t m[9] = {co, s * rc / 4096, -s * rs / 4096,
                          -s, co * rc / 4096, -co * rs / 4096,
                          0, rs, rc};
    set_matrix(c, object, m);
}

// A sarge's heading from the first row of its matrix, (m01, m00) the
// way it faces (big-shoe-host.md), to the nearest 16th of a step.
int32_t heading_of(uint32_t sarge) {
    const int32_t fx = int16_t(guest_word(sarge + 4u) >> 16);
    const int32_t fy = int16_t(guest_word(sarge + 4u) & 0xffffu);
    int32_t best = 0;
    int64_t best_dot = INT64_MIN;
    for (int32_t h = 0; h < 4096; h += 16) {
        const int64_t dot = int64_t(fx) * toy_sine(h) + int64_t(fy) * toy_cosine(h);
        if (dot > best_dot) {
            best_dot = dot;
            best = h;
        }
    }
    return best;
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
        level.feet[i] = make_toy(c, descriptor(pack, foot_models[0]));
        level.shadows[i] = make_toy(c, descriptor(pack, shadow_models[0]));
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
            place(c, shadow, stomp.at.x, stomp.at.y);
            place(c, foot, stomp.at.x, stomp.at.y);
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

// Lava.
constexpr uint32_t ground_height = 0x800272a4u;  // FUN_800272a4(x, y), the terrain's height
const char* const patch_models[lava_sizes] = {"PATCH1", "PATCH2", "PATCH3", "PATCH4", "PATCH5", "PATCH6"};

void spawn_lava(CPU* c) {
    for (auto& patch : level.patches) patch = make_toy(c, descriptor(packs.lava, patch_models[0]));
}

// Lays a patch on the ground's slope across its radius, turned by spin:
// the matrix is the slope's shear times a turn about the up axis. Whole
// numbers only, so every peer writes the same words.
void lay_patch(CPU* c, const Toy& toy, ToyPoint at, int32_t radius, int32_t spin) {
    const auto height = [&](int32_t x, int32_t y) { return int32_t(call(c, ground_height, uint32_t(x), uint32_t(y))); };
    const int32_t centre = height(at.x, at.y);
    const auto slope = [&](int32_t rise) { return std::clamp(rise * 2048 / radius, -8192, 8192); };
    const int32_t gx = slope(height(at.x + radius, at.y) - height(at.x - radius, at.y));
    const int32_t gy = slope(height(at.x, at.y + radius) - height(at.x, at.y - radius));
    const int32_t s = toy_sine(spin), co = toy_cosine(spin);
    // Shear: model (x, y, z) to (x, y, z + gx x + gy y), then the turn.
    const int32_t m[9] = {co, s, 0, -s, co, 0, (gx * co - gy * s) / 4096, (gx * s + gy * co) / 4096, 4096};
    set_matrix(c, toy.object, m);
    lift(c, toy.object, centre);
}

void update_lava(CPU* c, uint32_t now) {
    const LavaSettings& settings = packs.lava_settings;
    std::array<ToyPoint, 2> sarges{};
    int count = 0;
    for (const uint32_t sarge : level.sarges)
        if (sarge) sarges[std::size_t(count++)] = {int32_t(guest_word(sarge + 24u)), int32_t(guest_word(sarge + 28u))};
    LavaChange change;
    lava_update(level.lava, settings, now, sarges.data(), count, level.spots, level.random, change);
    for (std::size_t i = 0; i < level.patches.size(); ++i) {
        const LavaPatch& patch = level.lava.patches[i];
        Toy& toy = level.patches[i];
        if (!patch.open) continue;
        const int32_t radius = settings.radius[std::size_t(patch.size)];
        if (change.opened[i]) {
            place(c, toy, patch.at.x, patch.at.y);
            std::fprintf(stderr, "toys: lava opens at (%d,%d) at %u ms\n", patch.at.x, patch.at.y, now);
        }
        if (change.opened[i] || change.grew[i]) show(c, toy, descriptor(packs.lava, patch_models[patch.size]));
        // A slow turn makes the crust drift.
        lay_patch(c, toy, patch.at, radius, int32_t((now / 24u + i * 700u) % 4096u));
        if (change.burn) blast_at(c, toy.object, settings.damage, radius);
    }
}

// Bowling Ball.
constexpr uint32_t pad_records = 0x800dd748u;  // 0x7c a pad; +4 held, +6 pressed, +8 released
constexpr uint32_t pad_stride = 0x7cu;

void spawn_bowling(CPU* c) {
    const ToyPack* pack = packs.bowling;
    level.ball = make_toy(c, descriptor(pack, "BALL"));
    level.pin = make_toy(c, descriptor(pack, "PIN"));
    level.lane = make_toy(c, descriptor(pack, "LANE"));
}

void update_bowling(CPU* c, uint32_t now) {
    constexpr int32_t edge = 8192, map_size = 0x3ffff;
    const ToyPack* pack = packs.bowling;
    const BowlingSettings& settings = packs.bowling_settings;
    std::array<BowlingSarge, 2> sarges{};
    for (std::size_t i = 0; i < sarges.size(); ++i) {
        const uint32_t sarge = level.sarges[i];
        if (!sarge) continue;
        sarges[i] = {true, {int32_t(guest_word(sarge + 24u)), int32_t(guest_word(sarge + 28u))}, heading_of(sarge),
                     uint16_t(guest_word(pad_records + uint32_t(i) * pad_stride + 4u))};
    }
    BowlingState& state = level.bowling;
    BowlingChange change;
    bowling_update(state, settings, now, sarges.data(), int(sarges.size()), level.spots, level.random, change);
    if (change.pin_shown) {
        place(c, level.pin, state.pin.x, state.pin.y);
        show(c, level.pin, descriptor(pack, "PIN"));
        std::fprintf(stderr, "toys: bowling pin at (%d,%d) at %u ms\n", state.pin.x, state.pin.y, now);
    }
    if (state.phase == BowlingPhase::pin) {
        turn(c, level.pin.object, int32_t(now % 4096u));
        lift(c, level.pin.object, int32_t(guest_word(level.pin.object + 32u)));
    }
    if (change.aim_began) {
        hide(c, level.pin);
        place(c, level.lane, state.ball.x, state.ball.y);
        show(c, level.lane, descriptor(pack, "LANE"));
        std::fprintf(stderr, "toys: player %u (sarge %08x) aims the bowling ball at %u ms\n", state.player,
                     level.sarges[state.player], now);
    }
    if (change.aim_began || change.aimed) {
        turn(c, level.lane.object, state.heading);
        lift(c, level.lane.object, int32_t(guest_word(level.lane.object + 32u)));
    }
    if (change.released) {
        hide(c, level.lane);
        place(c, level.ball, state.ball.x, state.ball.y);
        level.ball_ground = int32_t(guest_word(level.ball.object + 32u));
        show(c, level.ball, descriptor(pack, "BALL"));
        turn(c, level.ball.object, state.heading);
        lift(c, level.ball.object, level.ball_ground + settings.ball_size);
        std::fprintf(stderr, "toys: bowling ball rolls from (%d,%d) heading %d at %u ms\n", state.ball.x,
                     state.ball.y, state.heading, now);
    }
    if (change.rolled) {
        if (state.ball.x < edge || state.ball.y < edge || state.ball.x > map_size - edge ||
            state.ball.y > map_size - edge) {
            bowling_stop(state, now, change);
        } else {
            place(c, level.ball, state.ball.x, state.ball.y);
            const int32_t ground = int32_t(guest_word(level.ball.object + 32u));
            if (ground - level.ball_ground > settings.climb) {
                // Back to where it was, against the rise.
                state.ball.x -= settings.speed / 30 * toy_sine(state.heading) / 4096;
                state.ball.y -= settings.speed / 30 * toy_cosine(state.heading) / 4096;
                place(c, level.ball, state.ball.x, state.ball.y);
                bowling_stop(state, now, change);
            }
            level.ball_ground = int32_t(guest_word(level.ball.object + 32u));
        }
        turn(c, level.ball.object, state.heading, state.spin);
        lift(c, level.ball.object, level.ball_ground + settings.ball_size);
    }
    if (change.hit) blast_at(c, level.ball.object, settings.damage, settings.radius);
    if (change.done) hide(c, level.ball);
}

// The aiming sarge stands: it sees no buttons and a centred stick.
bool hold_still(CPU* c, uint32_t sarge, uint32_t player) {
    const bool bowling = packs.bowling && level.bowling.phase == BowlingPhase::aiming && level.bowling.player == player;
    if (!bowling) return false;
    const uint32_t record = pad_records + player * pad_stride;
    const uint32_t held = guest_word(record + 4u);
    const uint32_t released = guest_word(record + 8u);
    const uint32_t ra = c->r[31];
    am3d_sw(c, record + 4u, 0u);
    am3d_sw(c, record + 8u, 0u);
    c->r[4] = sarge;
    guest_call(c, sarge_input);
    am3d_sw(c, record + 4u, held);
    am3d_sw(c, record + 8u, released);
    c->r[31] = ra;
    return true;
}

void update(CPU* c) {
    const uint32_t now = guest_word(clock);
    if (now == level.last_update) return;
    level.last_update = now;
    if (!level.spawned) {
        level.spawned = true;
        level.random.state ^= now * 2654435761u;
        if (packs.stampede) spawn_stampede(c);
        if (packs.bowling) spawn_bowling(c);
        if (packs.lava) spawn_lava(c);
    }
    if (packs.stampede) update_stampede(c, now);
    if (packs.bowling) update_bowling(c, now);
    if (packs.lava) update_lava(c, now);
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
            if (level.sarges[player] != sarge)
                std::fprintf(stderr, "toys: player %u is sarge %08x\n", player, sarge);
            level.sarges[player] = sarge;
            level.spots.note({int32_t(guest_word(sarge + 24u)), int32_t(guest_word(sarge + 28u))}, guest_word(clock));
            return hold_still(c, sarge, player);
        }
        return false;
    }
    update(c);
    return false;
}

}  // namespace am3d::recomp::detail
