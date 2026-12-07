// SPDX-License-Identifier: GPL-3.0-or-later
#include "frame_blend.hpp"

#include "gp0_commands.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <unordered_map>

namespace am3d::platform {
namespace {

struct InputKey {
    std::uint32_t pc, vxy, vz;
    bool operator==(const InputKey& other) const {
        return pc == other.pc && vxy == other.vxy && vz == other.vz;
    }
};

struct InputKeyHash {
    std::size_t operator()(const InputKey& key) const {
        std::uint64_t h = key.pc;
        h = h * 0x9e3779b97f4a7c15ull ^ key.vxy;
        h = h * 0x9e3779b97f4a7c15ull ^ key.vz;
        return std::size_t(h ^ (h >> 29));
    }
};

std::int16_t low(std::uint32_t xy) { return std::int16_t(xy & 0xffffu); }
std::int16_t high(std::uint32_t xy) { return std::int16_t(xy >> 16); }

// Offsets of the vertex position words in one GP0 command.
void position_words(const std::uint32_t* command, std::size_t length, std::vector<std::size_t>& out) {
    out.clear();
    const unsigned op = command[0] >> 24;
    switch (op >> 5) {
    case 1: {  // polygon: [color] xy [uv] per vertex, color first only when flat
        const unsigned vertices = (op & 8) != 0 ? 4 : 3;
        const bool textured = (op & 4) != 0, gouraud = (op & 16) != 0;
        std::size_t i = 1;
        for (unsigned v = 0; v < vertices; ++v) {
            if (gouraud && v > 0) ++i;
            out.push_back(i);
            i += textured ? 2 : 1;
        }
        break;
    }
    case 2: {  // line or polyline, the terminator excluded
        const bool gouraud = (op & 16) != 0;
        const std::size_t end = (op & 8) != 0 ? length - 1 : length;
        for (std::size_t i = 1; i < end; i += gouraud ? 2 : 1) out.push_back(i);
        break;
    }
    case 3: out.push_back(1); break;  // rectangle
    default: break;
    }
}

}  // namespace

FrameBlend prepare_frame_blend(const std::vector<std::uint32_t>& words_b,
                               const std::vector<GteProjection>& frame_a,
                               const std::vector<GteProjection>& frame_b, int max_shift) {
    FrameBlend blend;
    blend.words = words_b;

    std::unordered_map<InputKey, std::vector<const GteProjection*>, InputKeyHash> in_a;
    in_a.reserve(frame_a.size());
    for (const auto& p : frame_a) in_a[{p.pc, p.vxy, p.vz}].push_back(&p);

    // Where each projection of B was in A, or nothing.
    constexpr std::uint64_t none = std::numeric_limits<std::uint64_t>::max();
    std::unordered_map<std::uint32_t, std::uint64_t> target_by_sxy;
    target_by_sxy.reserve(frame_b.size());
    constexpr std::uint64_t ambiguous = none - 1;
    for (const auto& p : frame_b) {
        std::uint64_t target = none;
        const auto found = in_a.find({p.pc, p.vxy, p.vz});
        if (found != in_a.end()) {
            const GteProjection* best = nullptr;
            std::int64_t best_distance = std::numeric_limits<std::int64_t>::max();
            for (const GteProjection* a : found->second) {
                const std::int64_t distance = std::llabs(std::int64_t(a->tx) - p.tx) +
                                              std::llabs(std::int64_t(a->ty) - p.ty) +
                                              std::llabs(std::int64_t(a->tz) - p.tz);
                if (distance < best_distance) {
                    best_distance = distance;
                    best = a;
                }
            }
            target = best->sxy;
        }
        // Two projections of B with the same screen XY must agree on A.
        const auto [slot, inserted] = target_by_sxy.emplace(p.sxy, target);
        if (!inserted && slot->second != target) slot->second = ambiguous;
    }

    std::vector<std::size_t> offsets;
    std::vector<FrameBlendMove> pending;
    // Positions held back on a primitive that did not move, by stream index.
    std::vector<std::size_t> held;
    // Screen XY of B that a moved primitive carries back to A.
    std::unordered_map<std::uint32_t, std::uint32_t> moved_xy;
    for (std::size_t i = 0; i < blend.words.size();) {
        const std::size_t length = gp0_command_words(blend.words.data() + i, blend.words.size() - i);
        if (length == 0 || length > blend.words.size() - i) break;
        position_words(blend.words.data() + i, length, offsets);
        if (!offsets.empty()) {
            ++blend.primitives;
            pending.clear();
            bool movable = true;
            for (const std::size_t offset : offsets) {
                const std::uint32_t xy = blend.words[i + offset];
                const auto found = target_by_sxy.find(xy);
                if (found == target_by_sxy.end() || found->second >= ambiguous) {
                    movable = false;
                    break;
                }
                const std::uint32_t a = std::uint32_t(found->second);
                if (std::abs(low(a) - low(xy)) > max_shift || std::abs(high(a) - high(xy)) > max_shift) {
                    movable = false;
                    break;
                }
                pending.push_back({i + offset, low(a), high(a), low(xy), high(xy)});
            }
            if (movable) {
                ++blend.moved;
                for (const auto& move : pending)
                    moved_xy.emplace(blend.words[move.word], std::uint32_t(std::uint16_t(move.ax)) |
                                                                 std::uint32_t(std::uint16_t(move.ay)) << 16);
                blend.moves.insert(blend.moves.end(), pending.begin(), pending.end());
            } else {
                for (const std::size_t offset : offsets) held.push_back(i + offset);
            }
        }
        i += length;
    }
    // A primitive that stays still shares corners with neighbours that move.
    // Those corners follow the neighbours, or the shared edge opens a crack
    // that shows the picture underneath.
    for (const std::size_t word : held) {
        const std::uint32_t xy = blend.words[word];
        const auto found = moved_xy.find(xy);
        if (found == moved_xy.end()) continue;
        blend.moves.push_back({word, low(found->second), high(found->second), low(xy), high(xy)});
        ++blend.shared;
    }
    return blend;
}

void apply_frame_blend(const FrameBlend& blend, double t, std::vector<std::uint32_t>& out) {
    out = blend.words;
    if (t >= 1.0) return;
    if (t < 0.0) t = 0.0;
    for (const auto& move : blend.moves) {
        const long x = std::lround(move.ax + (move.bx - move.ax) * t);
        const long y = std::lround(move.ay + (move.by - move.ay) * t);
        out[move.word] = (std::uint32_t(y) << 16) | (std::uint32_t(x) & 0xffffu);
    }
}

std::size_t close_blend_cracks(FillVram& picture, const Gp0Coverage& blended, const Gp0Coverage& frame_b,
                               const GpuDisplay& region) {
    constexpr std::size_t width = FillVram::width, height = FillVram::height;
    if (blended.size() < width * height || frame_b.size() < width * height) return 0;
    const std::size_t x0 = std::min<std::size_t>(region.x, width);
    const std::size_t y0 = std::min<std::size_t>(region.y, height);
    const std::size_t x1 = std::min<std::size_t>(x0 + region.width, width);
    const std::size_t y1 = std::min<std::size_t>(y0 + region.height, height);
    if (x1 - x0 < 3 || y1 - y0 < 3) return 0;
    std::vector<std::uint8_t> closed_here((x1 - x0) * (y1 - y0), 0);
    std::size_t closed = 0;
    // One pass along rows (step 1) or columns (step width). first and last
    // are the covered pixels around a run of uncovered ones.
    const auto close_run = [&](std::size_t first, std::size_t last, std::size_t step) {
        const std::size_t length = (last - first) / step - 1;
        if (length == 0 || length > 2) return;
        if (blended[first] == blended[last]) return;
        bool drawn_in_b = false;
        for (std::size_t p = first + step; p < last; p += step) drawn_in_b = drawn_in_b || frame_b[p] != 0;
        if (!drawn_in_b) return;
        std::size_t k = 0;
        for (std::size_t p = first + step; p < last; p += step, ++k) {
            const std::size_t x = p % width, y = p / width;
            std::uint8_t& mark = closed_here[(y - y0) * (x1 - x0) + (x - x0)];
            if (mark) continue;
            const std::size_t from = k * 2 < length ? first : last;
            picture.write_pixel(unsigned(x), unsigned(y), picture.pixel(unsigned(from % width), unsigned(from / width)));
            mark = 1;
            ++closed;
        }
    };
    for (std::size_t y = y0; y < y1; ++y) {
        std::size_t last_covered = SIZE_MAX;
        for (std::size_t x = x0; x < x1; ++x) {
            const std::size_t p = y * width + x;
            if (blended[p] == 0) continue;
            if (last_covered != SIZE_MAX && p - last_covered > 1) close_run(last_covered, p, 1);
            last_covered = p;
        }
    }
    for (std::size_t x = x0; x < x1; ++x) {
        std::size_t last_covered = SIZE_MAX;
        for (std::size_t y = y0; y < y1; ++y) {
            const std::size_t p = y * width + x;
            if (blended[p] == 0) continue;
            if (last_covered != SIZE_MAX && p - last_covered > width) close_run(last_covered, p, width);
            last_covered = p;
        }
    }
    return closed;
}

}  // namespace am3d::platform
