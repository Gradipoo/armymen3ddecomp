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
#include <cmath>
#include <cstdlib>
#include <set>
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
constexpr uint32_t heap_reserve = 10240u;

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
    const ToyPack* beads = nullptr;
    BeadSettings bead_settings;
    const ToyPack* jackbox = nullptr;
    JackSettings jack_settings;
    const ToyPack* lunchbox = nullptr;
    LunchboxSettings lunchbox_settings;
    std::vector<ToyFloor> lunchbox_floors;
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
    Toy ball, pin;
    std::array<Toy, 8> lane{};  // dashes, the last an arrow head
    int32_t ball_ground = 0;
    // Lava.
    LavaState lava;
    std::array<Toy, lava_patches> patches{};
    // Lunchbox Drop.
    LunchboxState lunchbox;
    Toy box, lid, house, present, box_shadow;
    int32_t box_base = 0;
    int32_t box_x0 = 0, box_y0 = 0, box_x1 = 0, box_y1 = 0;  // the floors' bounds in the world
    std::array<ToyPoint, 2> climb_from{};
    std::array<int32_t, 2> climb_z{};
    std::array<bool, 2> climb_known{};
    std::array<uint32_t, 2> pushed_since{};  // clock since a step was first refused, 0 none
    struct Leap {
        uint32_t since = 0;  // 0 none
        ToyPoint3 from;
        int32_t heading = 0;
    };
    std::array<Leap, 2> leaps{};  // a sarge jumping off a bead
    // Bead Maze.
    BeadState beads;
    std::array<Toy, wire_most> wires{};
    std::array<Toy, bead_most> bead_toys{};
    std::array<uint32_t, 2> pad_before{};
    std::set<uint32_t> standing_models;
    std::set<uint32_t> toy_objects;  // every object the host made, so a search can skip them  // toy models drawn by their farthest corner
    std::array<uint32_t, 2> pressed{};  // buttons pressed since the last update
    // Jack-in-the-Box.
    JackState jack;
    Toy jack_block, jack_star;
    int32_t block_from = 0;     // the block's height as it starts to drop
    bool block_landed = false;
    std::array<Toy, jack_tiles> jack_tiles_shown{};
    ToyPoint3 popped_at;
    uint32_t settling = 0;      // the object FUN_80031354 is setting down, or 0
    int32_t settle_height = 0;  // the ground at its centre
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
            } else if (pack.name == "JACKBOX") {
                packs.jackbox = &pack;
                packs.jack_settings = jack_settings(parse_toy_settings(pack.settings));
                std::fprintf(stderr, "toys: Letter Block is on\n");
            } else if (pack.name == "BEADS") {
                packs.beads = &pack;
                packs.bead_settings = bead_settings(parse_toy_settings(pack.settings));
                std::fprintf(stderr, "toys: Bead Maze is on\n");
            } else if (pack.name == "LUNCHBOX") {
                packs.lunchbox = &pack;
                packs.lunchbox_settings = lunchbox_settings(parse_toy_settings(pack.settings));
                packs.lunchbox_floors = parse_toy_floors(pack.settings);
                std::fprintf(stderr, "toys: Lunchbox Drop is on, %zu floors\n", packs.lunchbox_floors.size());
            }
        }
    }
    return packs;
}

bool any_toy() {
    const Packs& p = toy_packs();
    return p.stampede != nullptr || p.bowling != nullptr || p.lava != nullptr || p.lunchbox != nullptr ||
           p.beads != nullptr || p.jackbox != nullptr;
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

// The same with five to seven arguments: the fifth on go on the stack
// at sp + 16, sp + 20 and sp + 24, as the callee reads them.
uint32_t call6(CPU* c, uint32_t function, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4,
               uint32_t a5 = 0, uint32_t a6 = 0) {
    const uint32_t sp = c->r[29];
    c->r[29] = sp - 32u;
    am3d_sw(c, c->r[29] + 16u, a4);
    am3d_sw(c, c->r[29] + 20u, a5);
    am3d_sw(c, c->r[29] + 24u, a6);
    const uint32_t result = call(c, function, a0, a1, a2, a3);
    c->r[29] = sp;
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
    if (toy.object) level.toy_objects.insert(toy.object);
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
int32_t heading_toward(int32_t fx, int32_t fy);

int32_t heading_of(uint32_t sarge) {
    return heading_toward(int16_t(guest_word(sarge + 4u) >> 16), int16_t(guest_word(sarge + 4u) & 0xffffu));
}

// The heading of a way (x, y), to the nearest 16th of a step, in whole
// numbers so every peer agrees.
int32_t heading_toward(int32_t fx, int32_t fy) {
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

// Lunchbox Drop.
constexpr uint32_t relink = 0x800304fcu;  // FUN_800304fc, moves an object to the cell under it
constexpr uint32_t settle = 0x80031354u;  // FUN_80031354, sets an object down on the ground

int32_t ground_at(CPU* c, int32_t x, int32_t y) {
    return int32_t(call(c, ground_height, uint32_t(x), uint32_t(y)));
}

ToyPoint box_world(ToyPoint local) {
    const LunchboxState& box = level.lunchbox;
    const int64_t s = toy_sine(box.heading), co = toy_cosine(box.heading);
    return {box.at.x + int32_t((co * local.x + s * local.y) / 4096), box.at.y + int32_t((co * local.y - s * local.x) / 4096)};
}

// The lunchbox's floor over a world point, while it stands.
bool box_floor(int32_t x, int32_t y, int32_t& height) {
    if (!packs.lunchbox || !lunchbox_floors_up(level.lunchbox)) return false;
    if (x < level.box_x0 || x > level.box_x1 || y < level.box_y0 || y > level.box_y1) return false;
    const ToyPoint local = toy_local({x, y}, level.lunchbox.at, level.lunchbox.heading);
    int32_t floor = 0;
    if (!toy_floor_at(packs.lunchbox_floors, local.x, local.y, floor)) return false;
    height = level.box_base + floor;
    return true;
}

bool near_box(int32_t x, int32_t y, int32_t margin) {
    return packs.lunchbox && lunchbox_floors_up(level.lunchbox) && x >= level.box_x0 - margin &&
           x <= level.box_x1 + margin && y >= level.box_y0 - margin && y <= level.box_y1 + margin;
}

void spawn_lunchbox(CPU* c) {
    level.box = make_toy(c, descriptor(packs.lunchbox, "LUNCHBOX"));
    level.lid = make_toy(c, descriptor(packs.lunchbox, "LID"));
    level.house = make_toy(c, descriptor(packs.lunchbox, "HOUSE"));
    level.present = make_toy(c, descriptor(packs.lunchbox, "PRESENT"));
    level.box_shadow = make_toy(c, descriptor(packs.lunchbox, "LSHADOW"));
}

// Whether an object of the level, one the host did not make, stands
// within the lunchbox's footprint at box (its own frame: x0..x1, y0..y1)
// or within its radius of it. The walk is the blast's (FUN_8003d4f0):
// the collision cells of 8192 units at 0x800a03a8 + cx*1024 + cy*32,
// FUN_8007a3fc gives a cell's first link, a link is (object, next) and
// the cell's word +0x10 is its last; an object's radius is word +8 of
// what word +8 of its descriptor points to, else 100. Like the blast it
// skips an object whose byte +0x35 is 0xff.
bool objects_in(CPU* c, const LunchboxState& box, int32_t x0, int32_t y0, int32_t x1, int32_t y1) {
    constexpr uint32_t cells = 0x800a03a8u, first_link = 0x8007a3fcu;
    constexpr int32_t cell = 8192, map_size = 0x3ffff;
    const int32_t reach = std::max({-x0, x1, -y0, y1}) + 2000;
    const int32_t cx0 = std::max(0, box.at.x - reach) / cell, cx1 = std::min(map_size, box.at.x + reach) / cell;
    const int32_t cy0 = std::max(0, box.at.y - reach) / cell, cy1 = std::min(map_size, box.at.y + reach) / cell;
    for (int32_t cx = cx0; cx <= cx1; ++cx) {
        for (int32_t cy = cy0; cy <= cy1; ++cy) {
            const uint32_t head = cells + uint32_t(cx) * 1024u + uint32_t(cy) * 32u;
            const uint32_t last = guest_word(head + 0x10u);
            for (uint32_t link = call(c, first_link, head); link != 0u;) {
                const uint32_t object = guest_word(link);
                link = link == last ? 0u : guest_word(link + 4u);
                if (object == 0u || level.toy_objects.count(object) || guest_word(object) == 0u) continue;
                if ((guest_word(object + 0x34u) >> 8 & 0xffu) == 0xffu) continue;  // byte +0x35, as the blast skips
                if (std::find(level.sarges.begin(), level.sarges.end(), object) != level.sarges.end()) continue;
                const uint32_t shape = guest_word(guest_word(object) + 8u);
                // The radius is a sphere's, so a tall tree's reaches far past
                // its trunk: two thirds of it is taken for the ground it covers.
                const int32_t radius = (shape ? int32_t(guest_word(shape + 8u)) : 100) * 2 / 3;
                const ToyPoint local = toy_local({int32_t(guest_word(object + 24u)), int32_t(guest_word(object + 28u))},
                                                 box.at, box.heading);
                if (local.x > x0 - radius && local.x < x1 + radius && local.y > y0 - radius && local.y < y1 + radius)
                    return true;
            }
        }
    }
    return false;
}

// A spot where sarges have walked, away from them all, inside the map,
// flat enough under the lunchbox and its ruler, and clear of the level's
// own buildings and scenery. Sets the base height.
bool find_box_spot(CPU* c, const std::array<ToyPoint, 2>& sarges, int count) {
    const LunchboxSettings& s = packs.lunchbox_settings;
    constexpr int32_t edge = 16384, map_size = 0x3ffff;
    LunchboxState& box = level.lunchbox;
    // Many tries, up to 12000 from where sarges walked: the level's own
    // buildings stand near the paths.
    for (int attempt = 0; attempt < 60; ++attempt) {
        ToyPoint at = level.spots.pick(level.random);
        at.x += level.random.range(-12000, 12000);
        at.y += level.random.range(-12000, 12000);
        if (at.x < edge || at.y < edge || at.x > map_size - edge || at.y > map_size - edge) continue;
        bool clear = true;
        for (int k = 0; k < count && clear; ++k) {
            const int64_t dx = at.x - sarges[std::size_t(k)].x, dy = at.y - sarges[std::size_t(k)].y;
            clear = dx * dx + dy * dy >= int64_t(s.keep_away) * s.keep_away;
        }
        const LunchboxState saved = box;
        box.at = at;
        box.heading = level.random.range(0, 4095);
        int32_t low = INT32_MAX, high = INT32_MIN;
        int32_t x0 = INT32_MAX, y0 = INT32_MAX, x1 = INT32_MIN, y1 = INT32_MIN;
        for (const ToyFloor& f : packs.lunchbox_floors) {
            for (const ToyPoint corner : {ToyPoint{f.x0, f.y0}, ToyPoint{f.x1, f.y0}, ToyPoint{f.x0, f.y1}, ToyPoint{f.x1, f.y1}}) {
                const ToyPoint w = box_world(corner);
                x0 = std::min(x0, w.x), y0 = std::min(y0, w.y), x1 = std::max(x1, w.x), y1 = std::max(y1, w.y);
            }
        }
        // The ground under the tray: its corners, edges and middle.
        for (int32_t lx = -2600; lx <= 2600; lx += 1300)
            for (int32_t ly = -1800; ly <= 1950; ly += 1250) {
                const ToyPoint w = box_world({lx, ly});
                const int32_t g = ground_at(c, w.x, w.y);
                low = std::min(low, g), high = std::max(high, g);
            }
        // The box and the dollhouse's stairs in front. The open lid behind
        // may lie against something.
        if (high - low > s.flat || objects_in(c, box, -2700, -3400, 2700, 1900)) {
            box = saved;
            continue;
        }
        level.box_base = high;
        level.box_x0 = x0, level.box_y0 = y0, level.box_x1 = x1, level.box_y1 = y1;
        return true;
    }
    return false;
}

// What the pickup, FUN_80042b04, does for a weapon item: FUN_800429d0
// gives the weapon and its shots, then the name shows on the sarge's
// screen after FUN_80060b7c, and sound 0x19 plays.
struct Prize {
    int32_t item_case;
    uint32_t weapon;
    uint32_t shots_each;
    uint32_t name;  // the string the pickup shows
};
constexpr Prize prizes[] = {
    {4, 3u, 1u, 0x800c1aa8u},   // MORTAR
    {5, 4u, 1u, 0x800c1ad4u},   // BAZOOKA
    {6, 5u, 250u, 0x800c1a98u}, // FLAMETHROWER
    {7, 1u, 1u, 0x800c1adcu},   // AUTOMATIC RIFLE
    {8, 6u, 1u, 0x800c1af8u},   // EXPLOSIVES
    {9, 2u, 1u, 0x800c1aecu},   // GRENADES
    {12, 7u, 1u, 0x800c1accu},  // MINES
};

void give_prize(CPU* c, uint32_t sarge, int32_t item_case, int32_t shots) {
    const Prize* prize = &prizes[2];
    for (const Prize& p : prizes)
        if (p.item_case == item_case) prize = &p;
    const uint32_t screen = guest_word(mode_word) != 4u ? 4u : guest_word(sarge + 0x1ccu) != 0u ? 6u : 5u;
    call6(c, 0x80060b7cu, 0u, 0x8000u, 0u, 0u, 0u, 0x1000u);
    if (call(c, 0x800429d0u, sarge, prize->weapon, uint32_t(shots) * prize->shots_each, 0u) == 0u) return;
    call6(c, 0x800612d4u, 0u, 0u, prize->name, 1u, screen);
    call(c, 0x80045e54u, 0x19u, 0u);
}

// Rotation by the lunchbox's heading, scaled by scale / 4096.
void box_matrix(CPU* c, uint32_t object, int32_t scale, int32_t height = 4096) {
    const int32_t s = toy_sine(level.lunchbox.heading) * scale / 4096;
    const int32_t co = toy_cosine(level.lunchbox.heading) * scale / 4096;
    const int32_t m[9] = {co, s, 0, -s, co, 0, 0, 0, height};
    set_matrix(c, object, m);
}

// 0 to 4096 eased in and out, for a hinge or a pop-up.
int32_t ease(int32_t part) { return (4096 - toy_cosine(part / 2)) / 2; }

void update_lunchbox(CPU* c, uint32_t now) {
    const LunchboxSettings& settings = packs.lunchbox_settings;
    LunchboxState& state = level.lunchbox;
    std::array<ToyPoint, 2> sarges{};
    int count = 0;
    for (const uint32_t sarge : level.sarges)
        if (sarge) sarges[std::size_t(count++)] = {int32_t(guest_word(sarge + 24u)), int32_t(guest_word(sarge + 28u))};
    LunchboxChange change;
    lunchbox_update(state, settings, now, change);
    if (change.want_spot) {
        if (level.spots.empty() || !find_box_spot(c, sarges, count)) {
            lunchbox_retry(state, now);
            return;
        }
        lunchbox_drop(state, state.at, state.heading, now);
        place(c, level.box_shadow, state.at.x, state.at.y);
        place(c, level.box, state.at.x, state.at.y);
        place(c, level.house, state.at.x, state.at.y);
        show(c, level.box, level.box.base);
        show(c, level.house, level.house.base);
        const ToyPoint hinge = box_world({0, settings.hinge_y});
        place(c, level.lid, hinge.x, hinge.y);
        show(c, level.lid, level.lid.base);
        std::fprintf(stderr, "toys: a lunchbox falls at (%d,%d) heading %d base %d at %u ms\n", state.at.x,
                     state.at.y, state.heading, level.box_base, now);
        lunchbox_update(state, settings, now, change);
    }
    if (state.phase == LunchboxPhase::waiting) return;
    if (change.gone) {
        hide(c, level.box);
        hide(c, level.lid);
        hide(c, level.house);
        hide(c, level.present);
        hide(c, level.box_shadow);
        return;
    }
    if (change.landed) {
        blast_at(c, level.box.object, settings.damage, settings.radius);
        std::fprintf(stderr, "toys: the lunchbox lands at %u ms\n", now);
    }
    if (change.opened) {
        const ToyPoint spot = box_world({settings.prize_x, settings.prize_y});
        place(c, level.present, spot.x, spot.y);
        show(c, level.present, level.present.base);
        std::fprintf(stderr, "toys: the lunchbox is open at %u ms\n", now);
    }
    if (change.left) {
        hide(c, level.present);
        std::fprintf(stderr, "toys: the dollhouse folds away at %u ms\n", now);
    }
    // The shadow grows from a third to full size while the box falls.
    box_matrix(c, level.box_shadow.object, 1365 + change.shadow * 2731 / 4096);
    lift(c, level.box_shadow.object, level.box_base);
    show(c, level.box_shadow, change.shadow > 0 ? level.box_shadow.base : 0u);
    // Once the dollhouse is up the lunchbox and its lid lift away.
    if (change.box_gone) {
        hide(c, level.box);
        hide(c, level.lid);
    }
    box_matrix(c, level.box.object, 4096);
    lift(c, level.box.object, level.box_base + change.height + change.box_lift);
    // The dollhouse lies flat in the shut box and pops up once the lid
    // is open, like a pop-up book. At the end it folds down again.
    box_matrix(c, level.house.object, 4096, 400 + ease(change.unfold) * 3696 / 4096);
    lift(c, level.house.object, level.box_base + change.height);
    // The lid turns on its hinge at the back, over and down behind the
    // box, to 190 degrees, where its far edge meets the ground.
    constexpr int32_t open_angle = 2162;
    turn(c, level.lid.object, level.lunchbox.heading, -(ease(change.lid) * open_angle / 4096));
    lift(c, level.lid.object, level.box_base + change.height + change.box_lift + settings.hinge_z);
    if (level.present.model != 0u) {
        int32_t top = 0;
        const ToyPoint spot = box_world({settings.prize_x, settings.prize_y});
        box_floor(spot.x, spot.y, top);
        turn(c, level.present.object, int32_t(now / 3u % 4096u));
        lift(c, level.present.object, top + 40 + int32_t(toy_sine(int32_t(now / 2u % 4096u))) * 60 / 4096);
        for (const uint32_t sarge : level.sarges) {
            if (!sarge) continue;
            const ToyPoint at{int32_t(guest_word(sarge + 24u)), int32_t(guest_word(sarge + 28u))};
            const int64_t dx = at.x - spot.x, dy = at.y - spot.y;
            if (dx * dx + dy * dy > int64_t(settings.pickup) * settings.pickup) continue;
            if (int32_t(guest_word(sarge + 32u)) < top - 300) continue;
            give_prize(c, sarge, settings.prize, settings.ammo);
            hide(c, level.present);
            lunchbox_prize_taken(state, now);
            std::fprintf(stderr, "toys: sarge %08x takes the prize at %u ms\n", sarge, now);
            break;
        }
    }
}

// The ground with the lunchbox's floors, as the hook gives it.
int32_t floor_or_ground(CPU* c, int32_t x, int32_t y) {
    int32_t floor = INT32_MIN;
    box_floor(x, y, floor);
    return std::max(floor, ground_at(c, x, y));
}

// FUN_80031354 sets an object down: its height becomes the mean ground
// under the four corners method +0x9c gives. Beside a wall of the
// lunchbox a corner would lift the object onto the wall, so while it runs
// a corner more than Step above or below the centre counts as level with
// the centre.
uint32_t rider_of(uint32_t object);

bool settle_object(CPU* c) {
    const uint32_t object = c->r[4];
    const uint32_t rider = rider_of(object);
    if (rider < 2u) {
        // A rider stays on its bead.
        const uint32_t ra = c->r[31];
        const uint32_t z = guest_word(object + 32u);
        guest_call(c, settle);
        c->r[31] = ra;
        am3d_sw(c, object + 32u, z);
        am3d_sw(c, object + 0x2c8u, z);
        return true;
    }
    const int32_t x = int32_t(guest_word(object + 24u)), y = int32_t(guest_word(object + 28u));
    if (!near_box(x, y, 1024)) return false;
    level.settling = object;
    level.settle_height = floor_or_ground(c, x, y);
    const uint32_t ra = c->r[31];
    guest_call(c, settle);
    c->r[31] = ra;
    level.settling = 0;
    return true;
}

// The game has no climb limit: a sarge walks up any rise the ground
// gives, and one update can carry it 370 units, past a thin wall. On the
// lunchbox's floors the path of each step is walked in short pieces, and
// a sarge that would rise more than Step in one piece goes back where it
// was, at the height it had. The sarge keeps its position twice, at +0x18 and +0x2c0, and moves
// from the second (FUN_800439d0 writes both), so both go back.
void block_climbs(CPU* c) {
    constexpr int32_t piece = 64;
    for (std::size_t p = 0; p < level.sarges.size(); ++p) {
        const uint32_t sarge = level.sarges[p];
        if (!sarge) continue;
        ToyPoint at{int32_t(guest_word(sarge + 24u)), int32_t(guest_word(sarge + 28u))};
        const ToyPoint was = level.climb_from[p];
        int32_t dummy = 0;
        if (level.climb_known[p] && (at.x != was.x || at.y != was.y) &&
            (box_floor(at.x, at.y, dummy) || box_floor(was.x, was.y, dummy))) {
            const int64_t dx = at.x - was.x, dy = at.y - was.y;
            const int32_t length = int32_t(std::sqrt(double(dx * dx + dy * dy)));
            const int32_t pieces = std::max(1, length / piece);
            const int32_t from = floor_or_ground(c, was.x, was.y);
            const LunchboxSettings& s = packs.lunchbox_settings;
            int32_t last = from, highest = 0;
            for (int32_t k = 1; k <= pieces; ++k) {
                const int32_t h = floor_or_ground(c, was.x + int32_t(dx * k / pieces), was.y + int32_t(dy * k / pieces));
                highest = std::max(highest, h - last);
                last = h;
            }
            bool blocked = highest > s.step;
            // Pushing against a ledge for a while scrambles up it.
            const uint32_t now = guest_word(clock);
            if (!blocked) level.pushed_since[p] = 0;
            else if (level.pushed_since[p] == 0) level.pushed_since[p] = now;
            else if (highest <= s.scale_up && now - level.pushed_since[p] >= uint32_t(s.scale_up_ms)) {
                blocked = false;
                level.pushed_since[p] = 0;
            }
            if (blocked) {
                for (const uint32_t offset : {0x18u, 0x2c0u}) {
                    am3d_sw(c, sarge + offset, uint32_t(was.x));
                    am3d_sw(c, sarge + offset + 4u, uint32_t(was.y));
                    am3d_sw(c, sarge + offset + 8u, uint32_t(level.climb_z[p]));
                }
                call(c, relink, sarge);
                at = was;
            }
        }
        level.climb_from[p] = at;
        level.climb_z[p] = int32_t(guest_word(sarge + 32u));
        level.climb_known[p] = true;
    }
}

// Bowling Ball.
constexpr uint32_t pad_records = 0x800dd748u;  // 0x7c a pad; +4 held, +6 pressed, +8 released
constexpr uint32_t pad_stride = 0x7cu;

void spawn_bowling(CPU* c) {
    const ToyPack* pack = packs.bowling;
    level.ball = make_toy(c, descriptor(pack, "BALL"));
    level.pin = make_toy(c, descriptor(pack, "PIN"));
    for (std::size_t k = 0; k < level.lane.size(); ++k)
        level.lane[k] = make_toy(c, descriptor(pack, k + 1 < level.lane.size() ? "DASH" : "ARROW"));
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
        std::fprintf(stderr, "toys: player %u (sarge %08x) aims the bowling ball at %u ms\n", state.player,
                     level.sarges[state.player], now);
    }
    if (change.aim_began || change.aimed) {
        // The lane: dashes each laid on the ground under it, so it shows
        // over hills, from where the ball starts.
        constexpr int32_t spacing = 1300;
        for (std::size_t k = 0; k < level.lane.size(); ++k) {
            Toy& dash = level.lane[k];
            const int32_t along = settings.start + int32_t(k) * spacing;
            const int32_t x = state.ball.x + along * toy_sine(state.heading) / 4096;
            const int32_t y = state.ball.y + along * toy_cosine(state.heading) / 4096;
            place(c, dash, x, y);
            show(c, dash, dash.base);
            turn(c, dash.object, state.heading);
            lift(c, dash.object, floor_or_ground(c, x, y));
        }
    }
    if (change.released) {
        for (Toy& dash : level.lane) hide(c, dash);
        place(c, level.ball, state.ball.x, state.ball.y);
        level.ball_ground = floor_or_ground(c, state.ball.x, state.ball.y);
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
            // The ground itself, not the height PLACEOBJECT settles the
            // ball at: that comes from the corners of its turned bounds,
            // so it jumped as the ball spun and stopped every roll.
            const int32_t ground = floor_or_ground(c, state.ball.x, state.ball.y);
            if (ground - level.ball_ground > settings.climb) {
                // Back to where it was, against the rise.
                state.ball.x -= settings.speed / 30 * toy_sine(state.heading) / 4096;
                state.ball.y -= settings.speed / 30 * toy_cosine(state.heading) / 4096;
                place(c, level.ball, state.ball.x, state.ball.y);
                bowling_stop(state, now, change);
            } else {
                level.ball_ground = ground;
            }
        }
        if (state.phase == BowlingPhase::resting)
            std::fprintf(stderr, "toys: the bowling ball stops after %d at %u ms\n", state.travelled, now);
        turn(c, level.ball.object, state.heading, state.spin);
        lift(c, level.ball.object, level.ball_ground + settings.ball_size);
    }
    if (change.hit) blast_at(c, level.ball.object, settings.damage, settings.radius);
    if (change.done) hide(c, level.ball);
}

// Bead Maze.
// Four painted beads; more than four repeat the paints.
const char* const bead_models[4] = {"BEAD1", "BEAD2", "BEAD3", "BEAD4"};

void spawn_beads(CPU* c) {
    for (auto& wire : level.wires) wire = make_toy(c, descriptor(packs.beads, "WIRE"));
    for (int k = 0; k < bead_most; ++k)
        level.bead_toys[std::size_t(k)] = make_toy(c, descriptor(packs.beads, bead_models[k % 4]));
}

// A wire piece from a to b: the model runs 4096 along +y, so the matrix's
// y column is the piece itself, x a level unit across it and z up.
void lay_wire(CPU* c, Toy& toy, ToyPoint3 a, ToyPoint3 b) {
    const int64_t dx = b.x - a.x, dy = b.y - a.y;
    const int64_t flat = std::max<int64_t>(1, int64_t(std::sqrt(double(dx * dx + dy * dy))));
    const int32_t m[9] = {int32_t(dy * 4096 / flat), int32_t(dx), 0,
                          int32_t(-dx * 4096 / flat), int32_t(dy), 0,
                          0, b.z - a.z, 4096};
    place(c, toy, a.x, a.y);
    show(c, toy, toy.base);
    set_matrix(c, toy.object, m);
    lift(c, toy.object, a.z);
}

ToyPoint3 feet_of(uint32_t sarge) {
    return {int32_t(guest_word(sarge + 24u)), int32_t(guest_word(sarge + 28u)), int32_t(guest_word(sarge + 32u))};
}

// A rider stands on its bead: both position copies (see block_climbs).
void carry(CPU* c, uint32_t sarge, ToyPoint3 at) {
    for (const uint32_t offset : {0x18u, 0x2c0u}) {
        am3d_sw(c, sarge + offset, uint32_t(at.x));
        am3d_sw(c, sarge + offset + 4u, uint32_t(at.y));
        am3d_sw(c, sarge + offset + 8u, uint32_t(at.z));
    }
}

void update_beads(CPU* c, uint32_t now) {
    const BeadSettings& settings = packs.bead_settings;
    BeadState& state = level.beads;
    std::array<ToyPoint3, 2> sarges{};
    int count = 0;
    for (std::size_t p = 0; p < level.sarges.size(); ++p) {
        if (level.sarges[p]) count = int(p) + 1;
        if (level.sarges[p]) sarges[p] = feet_of(level.sarges[p]);
    }
    BeadChange change;
    bead_update(state, settings, now, sarges.data(), count, level.pressed.data(), change);
    if (change.want_wire) {
        const std::vector<ToyPoint> stops = bead_stops(level.spots, settings.stops);
        if (stops.size() < 3) return;
        std::vector<ToyPoint3> wire =
            bead_wire(stops, [&](int32_t x, int32_t y) { return ground_at(c, x, y); }, settings);
        bead_set_wire(state, settings, std::move(wire), stops);
        for (std::size_t i = 0; i < level.wires.size(); ++i) {
            if (i < state.wire.size())
                lay_wire(c, level.wires[i], state.wire[i], state.wire[(i + 1) % state.wire.size()]);
            else
                hide(c, level.wires[i]);
        }
        std::fprintf(stderr, "toys: a bead maze of %zu pieces and %zu stops, %lld long, at %u ms\n", state.wire.size(),
                     stops.size(), (long long)state.length, now);
        return;
    }
    if (state.wire.empty()) return;
    for (int k = 0; k < settings.beads; ++k) {
        Toy& toy = level.bead_toys[std::size_t(k)];
        ToyPoint3 way;
        const ToyPoint3 at = bead_at(state, k, &way);
        place(c, toy, at.x, at.y);
        show(c, toy, toy.base);
        // Its hole along the wire: turned to the wire's heading, tipped to its slope.
        const int32_t flat = int32_t(std::sqrt(double(int64_t(way.x) * way.x + int64_t(way.y) * way.y)));
        turn(c, toy.object, heading_toward(way.x, way.y), heading_toward(way.z, flat));
        lift(c, toy.object, at.z);
    }
    for (std::size_t p = 0; p < level.sarges.size(); ++p) {
        const uint32_t sarge = level.sarges[p];
        if (!sarge) continue;
        if (change.boarded[p]) std::fprintf(stderr, "toys: player %zu rides a bead at %u ms\n", p, now);
        if (change.hopped[p]) std::fprintf(stderr, "toys: player %zu %s at %u ms\n", p,
                                           change.leapt[p] ? "jumps off" : "lets go", now);
        if (change.leapt[p]) level.leaps[p] = {now, feet_of(sarge), heading_of(sarge)};
        // A jump: forward and up for a moment, then the game lets it fall.
        Level::Leap& leap = level.leaps[p];
        if (leap.since != 0u) {
            constexpr uint32_t time = 450u;
            constexpr int32_t ahead = 1600, up = 500;
            const uint32_t t = now - leap.since;
            if (t >= time) {
                leap.since = 0;
            } else {
                const int32_t along = int32_t(int64_t(ahead) * t / time);
                ToyPoint3 at{leap.from.x + along * toy_sine(leap.heading) / 4096,
                             leap.from.y + along * toy_cosine(leap.heading) / 4096,
                             leap.from.z + int32_t(int64_t(up) * 4 * t * (time - t) / (int64_t(time) * time))};
                at.z = std::max(at.z, floor_or_ground(c, at.x, at.y));
                carry(c, sarge, at);
                call(c, relink, sarge);
                level.climb_known[p] = false;
            }
            continue;
        }
        const int bead = bead_ridden_by(state, int(p));
        if (bead < 0) continue;
        ToyPoint3 at = bead_at(state, bead);
        at.z += settings.bead_size;
        carry(c, sarge, at);
        call(c, relink, sarge);
        level.climb_known[p] = false;
    }
}

// Jack-in-the-Box.
constexpr uint32_t capture_event = 0x8009f860u;  // the flag capture's event word
const char* const tile_models[jack_tiles] = {"TILE1", "TILE2", "TILE3", "TILE4"};

void spawn_jack(CPU* c) {
    level.jack_block = make_toy(c, descriptor(packs.jackbox, "BLOCK"));
    level.jack_star = make_toy(c, descriptor(packs.jackbox, "STAR"));
    for (int k = 0; k < jack_tiles; ++k)
        level.jack_tiles_shown[std::size_t(k)] = make_toy(c, descriptor(packs.jackbox, tile_models[k]));
}

// A spot for the event star, where sarges have walked, away from both.
bool find_event_spot(const std::array<ToyPoint3, 2>& sarges, ToyPoint& at) {
    constexpr int32_t edge = 12000, map_size = 0x3ffff, away = 3000;
    for (int attempt = 0; attempt < 12; ++attempt) {
        ToyPoint p = level.spots.pick(level.random);
        p.x += level.random.range(-2000, 2000);
        p.y += level.random.range(-2000, 2000);
        if (p.x < edge || p.y < edge || p.x > map_size - edge || p.y > map_size - edge) continue;
        bool clear = true;
        for (const ToyPoint3& s : sarges) {
            const int64_t dx = p.x - s.x, dy = p.y - s.y;
            clear = clear && dx * dx + dy * dy >= int64_t(away) * away;
        }
        if (!clear) continue;
        at = p;
        return true;
    }
    return false;
}

void update_jack(CPU* c, uint32_t now) {
    const JackSettings& settings = packs.jack_settings;
    JackState& state = level.jack;
    std::array<ToyPoint3, 2> sarges{};
    int count = 0;
    for (std::size_t p = 0; p < level.sarges.size(); ++p)
        if (level.sarges[p]) sarges[p] = feet_of(level.sarges[p]), count = int(p) + 1;
    // The game starts once both sarges are in the match, not on a menu
    // over a loaded level.
    if (count < 2) return;
    JackChange change;
    jack_update(state, settings, now, sarges.data(), count, level.pressed.data(), level.random, change);
    if (change.started || change.next_box)
        std::fprintf(stderr, "toys: player %d has the jack-in-the-box at %u ms\n", state.holder, now);
    if (change.passed) std::fprintf(stderr, "toys: the box passes to player %d at %u ms\n", state.holder, now);
    if (change.want_event) {
        ToyPoint at;
        if (!level.spots.empty() && find_event_spot(sarges, at)) {
            jack_open_event(state, settings, at, level.random);
            place(c, level.jack_star, at.x, at.y);
            show(c, level.jack_star, level.jack_star.base);
            if (state.event == JackEvent::simon) {
                for (int k = 0; k < jack_tiles; ++k) {
                    const ToyPoint tile = jack_tile_centre(state, settings, k);
                    Toy& toy = level.jack_tiles_shown[std::size_t(k)];
                    place(c, toy, tile.x, tile.y);
                    show(c, toy, toy.base);
                    lay_patch(c, toy, tile, settings.tile_size, 0);
                }
            }
            std::fprintf(stderr, "toys: a %s event at (%d,%d) at %u ms\n",
                         state.event == JackEvent::combo ? "combo" : "Simon Says", at.x, at.y, now);
        } else {
            state.next_event = now + 2000u;
        }
    }
    if (change.event_began) std::fprintf(stderr, "toys: player %d starts the event at %u ms\n", state.player, now);
    if (change.event_won) std::fprintf(stderr, "toys: the event is won at %u ms\n", now);
    if (change.event_lost) std::fprintf(stderr, "toys: the event is lost at %u ms\n", now);
    if (change.event_closed) {
        hide(c, level.jack_star);
        for (Toy& tile : level.jack_tiles_shown) hide(c, tile);
    }
    if (state.event != JackEvent::none && level.jack_star.model != 0u) {
        turn(c, level.jack_star.object, int32_t(now / 2u % 4096u));
        const int32_t ground = ground_at(c, state.event_at.x, state.event_at.y);
        lift(c, level.jack_star.object, ground + 700 + toy_sine(int32_t(now % 4096u)) * 120 / 4096);
    }
    if (change.popped) {
        // The block drops: it lands on its holder after FallMs (below).
        level.block_from = int32_t(guest_word(level.jack_block.object + 32u));
        level.block_landed = false;
        std::fprintf(stderr, "toys: SQUASH! player %d has %d lives at %u ms\n", state.holder,
                     state.lives[std::size_t(state.holder)], now);
    }
    if (change.over) {
        // The match ends as a flag return ends it (call-8004232c.md): 4 at
        // the event word for player 1, 5 for player 2. FUN_80023c18 sees
        // the change and shows Player N Wins!
        am3d_sw(c, capture_event, 4u + uint32_t(state.winner));
        std::fprintf(stderr, "toys: player %d wins at %u ms\n", state.winner, now);
    }
    switch (state.phase) {
    case JackPhase::held: {
        const uint32_t sarge = level.sarges[std::size_t(state.holder)];
        if (!sarge) break;
        const ToyPoint3 at = feet_of(sarge);
        place(c, level.jack_block, at.x, at.y);
        show(c, level.jack_block, level.jack_block.base);
        // It hangs over the holder, sinks to half height in the last 10
        // seconds and shakes in the last 5.
        const int32_t sink = state.fuse < 10000 ? settings.hover / 2 * (10000 - state.fuse) / 10000 : 0;
        const int32_t shake = state.fuse < 5000 ? toy_sine(int32_t(now * 6u % 4096u)) * 120 / 4096 : 0;
        turn(c, level.jack_block.object, int32_t(now / 3u % 4096u), shake);
        lift(c, level.jack_block.object, at.z + settings.hover - sink);
        break;
    }
    case JackPhase::popping: {
        const uint32_t t = now - state.since;
        const uint32_t sarge = level.sarges[std::size_t(state.holder)];
        if (!level.block_landed) {
            // Falling, faster and faster, onto wherever the holder is.
            if (sarge) level.popped_at = feet_of(sarge);
            const ToyPoint3 at = level.popped_at;
            place(c, level.jack_block, at.x, at.y);
            if (t < uint32_t(settings.fall_ms)) {
                const int64_t drop = int64_t(level.block_from - at.z) * t * t / (int64_t(settings.fall_ms) * settings.fall_ms);
                lift(c, level.jack_block.object, level.block_from - int32_t(drop));
                break;
            }
            level.block_landed = true;
            lift(c, level.jack_block.object, at.z);
            blast_at(c, level.jack_block.object, settings.damage, 600);
            std::fprintf(stderr, "toys: the letter block lands on player %d at %u ms\n", state.holder, now);
        }
        // Landed: it squashes down and springs back.
        const uint32_t since = t - uint32_t(settings.fall_ms);
        const int32_t squash = since < 300u ? toy_sine(int32_t(since * 2048u / 300u)) * 1200 / 4096 : 0;
        const int32_t m[9] = {4096 + squash / 2, 0, 0, 0, 4096 + squash / 2, 0, 0, 0, 4096 - squash};
        set_matrix(c, level.jack_block.object, m);
        lift(c, level.jack_block.object, level.popped_at.z);
        break;
    }
    default:
        hide(c, level.jack_block);
        break;
    }
}

// The lines go on screen with the game's small font, FUN_8007c4ec(x, y,
// colour, 0, 0, box, text), which draws at once through DrawPrim. It is
// called after the frame's last order table, the full screen pass that
// FUN_80022c1c draws (return 0x80022e68), so the text is on top. The top
// half of the picture is player 0's, the bottom player 1's.
constexpr uint32_t draw_order_table = 0x8007c11cu;  // DrawSync, then DrawOTag
constexpr uint32_t full_screen_pass = 0x80022e68u;
constexpr uint32_t small_font = 0x8007c4ecu;

void draw_jack_lines(CPU* c) {
    const uint32_t now = guest_word(clock);
    const uint32_t sp = c->r[29];
    c->r[29] = sp - 96u;
    const uint32_t text = c->r[29] + 32u;
    for (int p = 0; p < 2; ++p) {
        const std::vector<std::string> lines = jack_lines(level.jack, packs.jack_settings, p, now);
        for (std::size_t i = 0; i < lines.size(); ++i) {
            const std::string& line = lines[i];
            const std::size_t length = std::min<std::size_t>(line.size(), 56);
            for (std::size_t k = 0; k < length; ++k) am3d_sb(c, text + uint32_t(k), uint8_t(line[k]));
            am3d_sb(c, text + uint32_t(length), 0u);
            const uint32_t colour = line.rfind("CONTROLS", 0) == 0 ? 0x5050ffu : i == 0 ? 0xffffffu : 0x40e8ffu;
            call6(c, small_font, 16u, uint32_t(8 + 120 * p + 11 * int(i)), colour, 0u, 0u, 1u, text);
        }
    }
    c->r[29] = sp;
}

uint32_t rider_of(uint32_t object) {
    if (!packs.beads) return 2u;
    for (std::size_t p = 0; p < level.sarges.size(); ++p)
        if (level.sarges[p] == object && bead_ridden_by(level.beads, int(p)) >= 0) return uint32_t(p);
    return 2u;
}

// The aiming sarge stands: it sees no buttons and a centred stick. So
// does a sarge doing a combo. A rider does not walk: it sees no Up or
// Down, and Square is its jump. A sarge that lost an event has Up and
// Down, Left and Right swapped.
bool hold_still(CPU* c, uint32_t sarge, uint32_t player) {
    const bool bowling = packs.bowling && level.bowling.phase == BowlingPhase::aiming && level.bowling.player == player;
    const bool riding = packs.beads && bead_ridden_by(level.beads, int(player)) >= 0;
    const bool combo = packs.jackbox && level.jack.event == JackEvent::combo && level.jack.player == int(player);
    const bool scrambled = packs.jackbox && jack_scrambled(level.jack, int(player), guest_word(clock));
    if (!bowling && !riding && !combo && !scrambled) return false;
    const uint32_t hidden =
        bowling || combo ? 0xffffu : riding ? uint32_t(toy_pad_up | toy_pad_down | toy_pad_square) : 0u;
    const uint32_t mask = ~(hidden | hidden << 16);
    const uint32_t record = pad_records + player * pad_stride;
    const uint32_t held = guest_word(record + 4u);
    const uint32_t released = guest_word(record + 8u);
    const uint32_t ra = c->r[31];
    // Mixed-up controls: Up is Down and Left is Right.
    const auto mix = [&](uint32_t word) { return scrambled ? jack_scramble(word) : word; };
    am3d_sw(c, record + 4u, mix(held) & mask);
    am3d_sw(c, record + 8u, mix(released) & mask);
    c->r[4] = sarge;
    guest_call(c, sarge_input);
    am3d_sw(c, record + 4u, held);
    am3d_sw(c, record + 8u, released);
    c->r[31] = ra;
    return true;
}

// How the game sorts a model's triangles (FUN_80026934): each one goes in
// the order table by the depth of one corner. A draw list entry below 14,
// the level's scenery, uses the farthest corner, so a hill in front still
// covers it. Others, the units, use the nearest. A toy gets the units'
// setting, and a big one then jumps in front of hills and of a sarge
// beside it. So a toy that stands up is drawn as scenery. A flat toy on
// the ground keeps the nearest corner, which keeps it over the ground.
constexpr uint32_t draw_model = 0x80026934u;

bool lies_flat(const std::string& model) {
    for (const char* flat : {"SHADOW", "PATCH", "LSHADOW", "DASH", "ARROW", "TILE"})
        if (model.rfind(flat, 0) == 0) return true;
    return false;
}

void note_standing_models() {
    for (const ToyPack* pack : {packs.stampede, packs.bowling, packs.lava, packs.lunchbox, packs.beads, packs.jackbox}) {
        if (!pack) continue;
        for (const ToyModel& model : pack->models) {
            const uint32_t shown = descriptor(pack, model.name.c_str());
            // The draw gets the instance the descriptor's first word names.
            if (shown && !lies_flat(model.name)) level.standing_models.insert(guest_word(shown));
        }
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
        if (packs.bowling) spawn_bowling(c);
        if (packs.lava) spawn_lava(c);
        if (packs.lunchbox) spawn_lunchbox(c);
        if (packs.beads) spawn_beads(c);
        if (packs.jackbox) spawn_jack(c);
        note_standing_models();
    }
    for (std::size_t p = 0; p < level.sarges.size(); ++p) {
        const uint32_t held = guest_word(pad_records + uint32_t(p) * pad_stride + 4u) & 0xffffu;
        level.pressed[p] = held & ~level.pad_before[p];
        level.pad_before[p] = held;
    }
    if (packs.stampede) update_stampede(c, now);
    if (packs.bowling) update_bowling(c, now);
    if (packs.lava) update_lava(c, now);
    if (packs.lunchbox) {
        block_climbs(c);
        update_lunchbox(c, now);
    }
    if (packs.beads) update_beads(c, now);
    if (packs.jackbox) update_jack(c, now);
}

}  // namespace

bool toys_dispatch(CPU* c, uint32_t addr) {
    if (addr != level_setup && addr != sarge_input && addr != camera_tick && addr != largest_free &&
        addr != ground_height && addr != settle && addr != draw_order_table && addr != draw_model)
        return false;
    if (!any_toy()) return false;
    if (addr == settle) return settle_object(c);
    if (addr == draw_model) {
        if (level.standing_models.count(c->r[4])) c->r[7] = 0u;
        return false;
    }
    if (addr == draw_order_table) {
        if (!packs.jackbox || guest_word(mode_word) != 4u || c->r[31] != full_screen_pass || !level.sarges[0] ||
            !level.sarges[1])
            return false;
        const uint32_t ra = c->r[31];
        guest_call(c, addr);
        c->r[31] = ra;
        draw_jack_lines(c);
        return true;
    }
    if (addr == ground_height) {
        // The lunchbox's floors raise the ground under them.
        int32_t floor = 0;
        if (level.settling) {
            const int32_t x = int32_t(c->r[4]), y = int32_t(c->r[5]);
            const uint32_t ra = c->r[31];
            int32_t height = floor_or_ground(c, x, y);
            if (std::abs(height - level.settle_height) > packs.lunchbox_settings.step) height = level.settle_height;
            c->r[31] = ra;
            c->r[2] = uint32_t(height);
            return true;
        }
        if (!box_floor(int32_t(c->r[4]), int32_t(c->r[5]), floor)) return false;
        const uint32_t ra = c->r[31];
        guest_call(c, addr);
        c->r[31] = ra;
        if (int32_t(c->r[2]) < floor) c->r[2] = uint32_t(floor);
        return true;
    }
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
            level.spots.note({int32_t(guest_word(sarge + 24u)), int32_t(guest_word(sarge + 28u))}, guest_word(clock),
                             int(player));
            return hold_still(c, sarge, player);
        }
        return false;
    }
    update(c);
    return false;
}

}  // namespace am3d::recomp::detail
