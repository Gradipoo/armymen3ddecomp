// SPDX-License-Identifier: GPL-3.0-or-later
#include "toy_kit.hpp"

#include <algorithm>
#include <cstring>

namespace am3d::recomp::detail {
namespace {

std::uint32_t word_at(const std::vector<std::uint8_t>& bytes, std::size_t at) {
    if (at + 4 > bytes.size()) return 0;
    return std::uint32_t(bytes[at]) | std::uint32_t(bytes[at + 1]) << 8 | std::uint32_t(bytes[at + 2]) << 16 |
           std::uint32_t(bytes[at + 3]) << 24;
}

std::uint16_t half_at(const std::vector<std::uint8_t>& bytes, std::size_t at) {
    if (at + 2 > bytes.size()) return 0;
    return std::uint16_t(bytes[at] | bytes[at + 1] << 8);
}

void put_word(std::vector<std::uint8_t>& bytes, std::size_t at, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) bytes[at + i] = std::uint8_t(value >> (8 * i));
}

void append_word(std::vector<std::uint8_t>& bytes, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) bytes.push_back(std::uint8_t(value >> (8 * i)));
}

void pad4(std::vector<std::uint8_t>& bytes) {
    while (bytes.size() % 4) bytes.push_back(0);
}

std::size_t padded(std::size_t size) { return (size + 3) & ~std::size_t(3); }

struct Rect {
    int x0, y0, x1, y1;  // half words, x1 and y1 past the end
    bool overlaps(const Rect& other) const {
        return x0 < other.x1 && other.x0 < x1 && y0 < other.y1 && other.y0 < y1;
    }
};

// The VRAM rectangles a TIM fills: its palette, if any, and its image.
// Empty when the bytes are not a TIM.
std::vector<Rect> tim_rects(const std::vector<std::uint8_t>& tim) {
    std::vector<Rect> rects;
    if (word_at(tim, 0) != 0x10u) return rects;
    std::size_t at = 8;
    const int blocks = (word_at(tim, 4) & 8u) ? 2 : 1;
    for (int block = 0; block < blocks; ++block) {
        const std::uint32_t size = word_at(tim, at);
        if (size < 12 || at + size > tim.size()) return {};
        const int x = half_at(tim, at + 4), y = half_at(tim, at + 6);
        rects.push_back({x, y, x + half_at(tim, at + 8), y + half_at(tim, at + 10)});
        at += size;
    }
    return rects;
}

// Sets material 0 of a 3MDL's commands to material. The commands run
// from the vertices to the bounds block, one word each; op 0x58 sets the
// material to the word's top byte.
void set_material(std::vector<std::uint8_t>& model, int material) {
    const std::uint32_t vertices = word_at(model, 8);
    const std::uint32_t bounds = word_at(model, 20);
    const std::size_t start = 24 + std::size_t(vertices) * 8;
    if (bounds > model.size()) return;
    for (std::size_t at = start; at + 4 <= bounds; at += 4) {
        const std::uint32_t command = word_at(model, at);
        if ((command & 0xfcu) == 0x58u && (command >> 24) == 0u)
            put_word(model, at, (command & 0x00ffffffu) | std::uint32_t(material) << 24);
    }
}

}  // namespace

std::uint32_t ToyPack::slot(const std::string& model) const {
    for (const auto& entry : models)
        if (entry.name == model) return entry.slot;
    return 0;
}

bool parse_toy_pack(const std::vector<std::uint8_t>& bytes, const std::string& name, ToyPack& pack) {
    if (bytes.size() < 16 || std::memcmp(bytes.data(), "TOY1", 4) != 0) return false;
    pack = ToyPack{};
    pack.name = name;
    std::transform(pack.name.begin(), pack.name.end(), pack.name.begin(),
                   [](unsigned char ch) { return char(std::toupper(ch)); });
    const std::uint32_t count = word_at(bytes, 4);
    const std::uint32_t texture = word_at(bytes, 8);
    const std::uint32_t settings = word_at(bytes, 12);
    std::size_t at = 16;
    if (count > 256) return false;
    for (std::uint32_t i = 0; i < count; ++i) {
        if (at + 12 > bytes.size()) return false;
        ToyModel model;
        const char* text = reinterpret_cast<const char*>(bytes.data() + at);
        model.name.assign(text, strnlen(text, 8));
        const std::uint32_t size = word_at(bytes, at + 8);
        at += 12;
        if (size < 24 || at + size > bytes.size() || std::memcmp(bytes.data() + at, "3MDL", 4) != 0) return false;
        model.bytes.assign(bytes.begin() + at, bytes.begin() + at + size);
        at += padded(size);
        pack.models.push_back(std::move(model));
    }
    if (at + texture > bytes.size()) return false;
    pack.texture.assign(bytes.begin() + at, bytes.begin() + at + texture);
    at += padded(texture);
    if (at + settings > bytes.size()) return false;
    pack.settings.assign(bytes.begin() + at, bytes.begin() + at + settings);
    return true;
}

std::vector<std::uint8_t> write_toy_pack(const ToyPack& pack) {
    std::vector<std::uint8_t> out{'T', 'O', 'Y', '1'};
    append_word(out, std::uint32_t(pack.models.size()));
    append_word(out, std::uint32_t(pack.texture.size()));
    append_word(out, std::uint32_t(pack.settings.size()));
    for (const auto& model : pack.models) {
        char name[8] = {};
        std::memcpy(name, model.name.data(), std::min<std::size_t>(8, model.name.size()));
        out.insert(out.end(), name, name + 8);
        append_word(out, std::uint32_t(model.bytes.size()));
        out.insert(out.end(), model.bytes.begin(), model.bytes.end());
        pad4(out);
    }
    out.insert(out.end(), pack.texture.begin(), pack.texture.end());
    pad4(out);
    out.insert(out.end(), pack.settings.begin(), pack.settings.end());
    return out;
}

std::vector<std::uint32_t> toy_model_slots() {
    std::vector<std::uint32_t> slots;
    for (std::uint32_t id = 701; id <= 767; ++id) slots.push_back(id);
    for (std::uint32_t id = 788; id <= 831; ++id) slots.push_back(id);
    return slots;
}

void assign_toy_slots(std::vector<ToyPack>& packs) {
    const auto slots = toy_model_slots();
    std::size_t next = 0;
    for (auto& pack : packs)
        for (auto& model : pack.models) model.slot = next < slots.size() ? slots[next++] : 0u;
}

std::vector<std::uint8_t> merge_toy_glb(const std::vector<std::uint8_t>& glb, const std::vector<ToyPack>& packs,
                                        const std::vector<int>& material_base) {
    constexpr std::size_t table_words = 896;
    if (glb.size() < table_words * 4) return glb;
    std::vector<std::uint8_t> out = glb;
    pad4(out);
    for (std::size_t p = 0; p < packs.size(); ++p) {
        const int material = p < material_base.size() ? material_base[p] : -1;
        for (const auto& model : packs[p].models) {
            if (model.slot == 0 || model.slot >= table_words || word_at(out, model.slot * 4) != 0) continue;
            std::vector<std::uint8_t> bytes = model.bytes;
            if (material >= 0) set_material(bytes, material);
            put_word(out, model.slot * 4, std::uint32_t(out.size()));
            out.insert(out.end(), bytes.begin(), bytes.end());
            pad4(out);
        }
    }
    return out;
}

std::vector<std::uint8_t> merge_toy_tms(const std::vector<std::uint8_t>& tms, const std::vector<ToyPack>& packs,
                                        std::vector<int>& material_base) {
    material_base.assign(packs.size(), -1);
    const std::uint32_t count = word_at(tms, 0);
    const std::size_t names_end = 4 + std::size_t(count) * 16;
    if (tms.size() < names_end || count > 1024) return tms;
    // The level's own textures.
    std::vector<Rect> taken;
    for (std::size_t at = names_end; at + 4 <= tms.size();) {
        const std::uint32_t size = word_at(tms, at);
        if (size == 0 || at + 4 + size > tms.size()) break;
        const std::vector<std::uint8_t> tim(tms.begin() + at + 4, tms.begin() + at + 4 + size);
        for (const auto& rect : tim_rects(tim)) taken.push_back(rect);
        at += 4 + size;
    }
    std::vector<std::uint8_t> names(tms.begin() + 4, tms.begin() + names_end);
    std::vector<std::uint8_t> data(tms.begin() + names_end, tms.end());
    std::uint32_t total = count;
    for (std::size_t p = 0; p < packs.size(); ++p) {
        const auto rects = tim_rects(packs[p].texture);
        if (rects.empty()) continue;
        const bool clear = std::none_of(rects.begin(), rects.end(), [&](const Rect& rect) {
            return std::any_of(taken.begin(), taken.end(), [&](const Rect& other) { return rect.overlaps(other); });
        });
        if (!clear) continue;
        taken.insert(taken.end(), rects.begin(), rects.end());
        char name[16] = {};
        std::memcpy(name, packs[p].name.data(), std::min<std::size_t>(11, packs[p].name.size()));
        std::memcpy(name + std::min<std::size_t>(11, packs[p].name.size()), ".TIM", 4);
        names.insert(names.end(), name, name + 16);
        append_word(data, std::uint32_t(packs[p].texture.size()));
        data.insert(data.end(), packs[p].texture.begin(), packs[p].texture.end());
        material_base[p] = int(total++);
    }
    std::vector<std::uint8_t> out;
    append_word(out, total);
    out.insert(out.end(), names.begin(), names.end());
    out.insert(out.end(), data.begin(), data.end());
    return out;
}

}  // namespace am3d::recomp::detail
