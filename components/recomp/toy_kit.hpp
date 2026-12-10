// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace am3d::recomp::detail {

// Toy packs, see docs/mods/toy-kit.md and docs/research/re/toy-kit.md. A
// mod ships DATA/<NAME>.TOY: its own models, one small texture and its
// settings. It changes no level file. When the disc mounts, the host
// merges every pack's models into each multiplayer level's GLB and its
// texture into the level's TMS, so several toy mods can be on at once.
//
// A pack, all words little endian:
//   0   "TOY1"
//   4   model count
//   8   texture size (a TIM, 0 for none)
//   12  settings size (text)
//   16  each model: an 8 byte name, a size word, the 3MDL bytes padded to 4
//   then the TIM padded to 4, then the settings text.
// A model's material 0 is the pack's texture.

struct ToyModel {
    std::string name;
    std::vector<std::uint8_t> bytes;  // a 3MDL block
    std::uint32_t slot = 0;           // GLB model id once assigned, 0 for none
};

struct ToyPack {
    std::string name;  // the file's stem, upper case
    std::vector<ToyModel> models;
    std::vector<std::uint8_t> texture;  // a TIM, or empty
    std::string settings;
    // The model id of a model by name, 0 when the pack has none.
    std::uint32_t slot(const std::string& model) const;
};

// False when the bytes are not a pack.
bool parse_toy_pack(const std::vector<std::uint8_t>& bytes, const std::string& name, ToyPack& pack);
std::vector<std::uint8_t> write_toy_pack(const ToyPack& pack);

// GLB model ids no level uses: 701 to 767, and 788 to 831 between the
// items (768 + subtype / 10, at most 787) and the ids from 832.
std::vector<std::uint32_t> toy_model_slots();

// Gives each model of the packs, in order, the next free id. Models past
// the last id keep slot 0.
void assign_toy_slots(std::vector<ToyPack>& packs);

// The level GLB with the packs' models appended. A model whose id the
// level already uses is left out. material_base[i] is the TMS index of
// pack i's texture, or -1 when it has none; each model's material 0
// becomes that index.
std::vector<std::uint8_t> merge_toy_glb(const std::vector<std::uint8_t>& glb, const std::vector<ToyPack>& packs,
                                        const std::vector<int>& material_base);

// The level TMS with each pack's texture appended. A texture whose image
// or palette overlaps the level's own or an earlier pack's in VRAM is
// left out. Fills material_base as merge_toy_glb takes it.
std::vector<std::uint8_t> merge_toy_tms(const std::vector<std::uint8_t>& tms, const std::vector<ToyPack>& packs,
                                        std::vector<int>& material_base);

}  // namespace am3d::recomp::detail
