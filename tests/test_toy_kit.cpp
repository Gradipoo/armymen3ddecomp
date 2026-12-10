// SPDX-License-Identifier: GPL-3.0-or-later
// Disc-free checks of toy packs: the file, the model ids and the merge
// into a level's GLB and TMS. The level files here are synthetic.
#include "toy_kit.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace am3d::recomp::detail;

static int failures = 0;

static void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

static void put32(std::vector<std::uint8_t>& out, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) out.push_back(std::uint8_t(value >> (8 * i)));
}

static void put16(std::vector<std::uint8_t>& out, std::uint16_t value) {
    out.push_back(std::uint8_t(value));
    out.push_back(std::uint8_t(value >> 8));
}

static std::uint32_t get32(const std::vector<std::uint8_t>& bytes, std::size_t at) {
    return std::uint32_t(bytes[at]) | std::uint32_t(bytes[at + 1]) << 8 | std::uint32_t(bytes[at + 2]) << 16 |
           std::uint32_t(bytes[at + 3]) << 24;
}

// A 3MDL with one vertex, a material command and the end.
static std::vector<std::uint8_t> model(std::uint32_t material) {
    std::vector<std::uint8_t> out{'3', 'M', 'D', 'L'};
    put32(out, 1);
    put32(out, 1);       // vertices
    put32(out, 0);       // faces
    put32(out, 0x1000);
    put32(out, 24 + 8 + 12);  // the bounds block follows the commands
    for (int i = 0; i < 3; ++i) put16(out, 0);
    put16(out, 0x8000);
    put32(out, (material << 24) | 0x58u);
    put32(out, (12u << 28) | 0x5cu);
    put32(out, 0x68u);
    for (int i = 0; i < 4; ++i) put32(out, 0xaa);
    return out;
}

// A 4 bit TIM with its palette at (px, py) and its image at (x, y).
static std::vector<std::uint8_t> tim(std::uint16_t px, std::uint16_t py, std::uint16_t x, std::uint16_t y) {
    std::vector<std::uint8_t> out;
    put32(out, 0x10);
    put32(out, 8);
    put32(out, 12 + 32);
    put16(out, px);
    put16(out, py);
    put16(out, 16);
    put16(out, 1);
    out.resize(out.size() + 32, 0);
    put32(out, 12 + 4 * 2 * 2);
    put16(out, x);
    put16(out, y);
    put16(out, 4);
    put16(out, 2);
    out.resize(out.size() + 16, 0x11);
    return out;
}

int main() {
    // 1. A pack reads back as written.
    ToyPack pack;
    pack.name = "LAVA";
    pack.models.push_back({"PATCH1", model(0), 0});
    pack.models.push_back({"PATCH2", model(0), 0});
    pack.texture = tim(288, 511, 288, 480);
    pack.settings = "GrowMs = 5000\r\n";
    const std::vector<std::uint8_t> file = write_toy_pack(pack);
    ToyPack read;
    check(parse_toy_pack(file, "lava", read), "pack read");
    check(read.name == "LAVA" && read.models.size() == 2 && read.models[1].name == "PATCH2", "pack names");
    check(read.models[0].bytes == pack.models[0].bytes && read.texture == pack.texture, "pack bytes");
    check(read.settings == pack.settings, "pack settings");
    std::vector<std::uint8_t> broken = file;
    broken[0] = 'X';
    check(!parse_toy_pack(broken, "LAVA", read), "a file that is not a pack");
    std::vector<std::uint8_t> short_file(file.begin(), file.begin() + 30);
    check(!parse_toy_pack(short_file, "LAVA", read), "a cut pack");

    // 2. Model ids in order across packs, from 701 and then from 788.
    std::vector<ToyPack> packs{pack, pack};
    packs[1].name = "BEADS";
    packs[1].texture = tim(256, 511, 256, 480);
    assign_toy_slots(packs);
    check(packs[0].models[0].slot == 701 && packs[1].models[1].slot == 704, "ids in order");
    check(packs[1].slot("PATCH2") == 704 && packs[1].slot("NONE") == 0, "id by name");
    std::vector<ToyPack> many(1);
    for (int i = 0; i < 120; ++i) many[0].models.push_back({"M", model(0), 0});
    assign_toy_slots(many);
    check(many[0].models[66].slot == 767 && many[0].models[67].slot == 788, "the second range");
    check(many[0].models[110].slot == 831 && many[0].models[111].slot == 0, "past the last id");

    // 3. TMS: the level's one texture, then each pack's. A pack whose
    // texture lands on the level's is left out.
    std::vector<std::uint8_t> tms;
    put32(tms, 1);
    const char name[16] = "GROUND.TIM";
    tms.insert(tms.end(), name, name + 16);
    const auto ground = tim(512, 500, 512, 0);
    put32(tms, std::uint32_t(ground.size()));
    tms.insert(tms.end(), ground.begin(), ground.end());
    std::vector<int> base;
    const auto merged_tms = merge_toy_tms(tms, packs, base);
    check(get32(merged_tms, 0) == 3 && base.size() == 2 && base[0] == 1 && base[1] == 2, "two textures added");
    check(std::memcmp(merged_tms.data() + 4 + 16, "LAVA.TIM", 9) == 0, "texture named after its pack");
    std::size_t at = 4 + 3 * 16;
    for (int k = 0; k < 3; ++k) at += 4 + get32(merged_tms, at);
    check(at == merged_tms.size(), "every texture walks to the end");
    packs[1].texture = tim(256, 511, 512, 0);
    merge_toy_tms(tms, packs, base);
    check(base[0] == 1 && base[1] == -1, "an overlapping texture is left out");

    // 4. GLB: a model goes to its id at the end of the file, with the
    // pack's material. An id the level uses is left alone.
    std::vector<std::uint8_t> glb(896 * 4, 0);
    const auto level_model = model(5);
    const std::uint32_t used = 702;
    glb[used * 4] = std::uint8_t(glb.size());
    glb[used * 4 + 1] = std::uint8_t(glb.size() >> 8);
    glb.insert(glb.end(), level_model.begin(), level_model.end());
    const auto merged = merge_toy_glb(glb, packs, {1, -1});
    const std::uint32_t first = get32(merged, 701 * 4);
    check(first == glb.size(), "first model appended");
    check(get32(merged, used * 4) == 896 * 4, "a used id keeps the level's model");
    check(std::memcmp(merged.data() + first, "3MDL", 4) == 0, "model bytes");
    check(get32(merged, first + 32) == ((1u << 24) | 0x58u), "material 0 became the pack's texture");
    const std::uint32_t other = get32(merged, 703 * 4);
    check(other != 0 && get32(merged, other + 32) == 0x58u, "a pack without a texture keeps material 0");

    if (failures == 0) std::printf("toy kit: ok\n");
    return failures == 0 ? 0 : 1;
}
