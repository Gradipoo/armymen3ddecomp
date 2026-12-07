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

// The GTE reads 16 bits of VZ. A stored register word can carry more.
InputKey key_of(const GteProjection& p) { return {p.pc, p.vxy, p.vz & 0xffffu}; }

using InputsOfA = std::unordered_map<InputKey, std::vector<const GteProjection*>, InputKeyHash>;

// A model drawn around a local origin gets new inputs when the origin
// moves. Terrain does this: one step of the camera across a grid cell adds
// one cell to every vertex input and takes it back out of TR. The vertex
// is the same point, so B's input plus the shift is its input in A.
struct InputShift {
    int dx = 0, dy = 0, dz = 0;
    bool operator==(const InputShift& other) const { return dx == other.dx && dy == other.dy && dz == other.dz; }
};

InputKey shifted(const InputKey& key, const InputShift& shift) {
    const std::uint32_t x = std::uint16_t(low(key.vxy) + shift.dx);
    const std::uint32_t y = std::uint16_t(high(key.vxy) + shift.dy);
    const std::uint32_t z = std::uint16_t(std::int16_t(key.vz & 0xffffu) + shift.dz);
    return {key.pc, x | y << 16, z};
}

// For each RTPS or RTPT site with many inputs of B missing from A, the one
// shift that finds most of its inputs in A. The misses vote for a few
// candidates. Each candidate is then checked against every input of the
// site, not only the misses: on flat ground an input one cell over has the
// same height, so most inputs still find a point in A, the wrong one. A
// site keeps a shift only when it finds more inputs than no shift.
std::unordered_map<std::uint32_t, InputShift> find_input_shifts(const std::vector<GteProjection>& frame_a,
                                                                const std::vector<GteProjection>& frame_b,
                                                                const InputsOfA& in_a) {
    constexpr std::size_t min_misses = 16, samples = 16, candidates = 4;
    std::unordered_map<std::uint32_t, std::vector<InputKey>> missing, all_b;
    for (const auto& p : frame_b) {
        const InputKey key = key_of(p);
        all_b[p.pc].push_back(key);
        if (in_a.find(key) == in_a.end()) missing[p.pc].push_back(key);
    }
    std::unordered_map<std::uint32_t, std::vector<InputKey>> inputs_a;
    std::unordered_map<std::uint32_t, InputShift> shifts;
    for (auto& [pc, keys] : missing) {
        if (keys.size() < min_misses) continue;
        if (inputs_a.empty())
            for (const auto& [key, unused] : in_a) inputs_a[key.pc].push_back(key);
        const auto site = inputs_a.find(pc);
        if (site == inputs_a.end()) continue;
        // Vote with a few misses spread over the list, then check the best
        // few shifts against every miss.
        std::unordered_map<std::uint64_t, std::pair<InputShift, std::size_t>> tally;
        const std::size_t step = std::max<std::size_t>(1, keys.size() / samples);
        for (std::size_t i = 0; i < keys.size(); i += step) {
            const InputKey& b = keys[i];
            for (const InputKey& a : site->second) {
                const InputShift shift{low(a.vxy) - low(b.vxy), high(a.vxy) - high(b.vxy),
                                       std::int16_t(a.vz) - std::int16_t(b.vz)};
                // Each difference fits in 17 bits.
                const std::uint64_t packed = std::uint64_t(shift.dx + 0x10000) << 40 |
                                             std::uint64_t(shift.dy + 0x10000) << 20 |
                                             std::uint64_t(shift.dz + 0x10000);
                auto& vote = tally[packed];
                vote.first = shift;
                ++vote.second;
            }
        }
        std::vector<std::pair<InputShift, std::size_t>> votes;
        votes.reserve(tally.size());
        for (const auto& [packed, vote] : tally) votes.push_back(vote);
        std::partial_sort(votes.begin(), votes.begin() + std::min(candidates, votes.size()), votes.end(),
                          [](const auto& l, const auto& r) { return l.second > r.second; });
        const std::vector<InputKey>& inputs = all_b[pc];
        std::size_t best_found = inputs.size() - keys.size();  // found with no shift
        for (std::size_t c = 0; c < std::min(candidates, votes.size()); ++c) {
            std::size_t found = 0;
            for (const InputKey& key : inputs) found += in_a.count(shifted(key, votes[c].first));
            if (found > best_found) {
                best_found = found;
                shifts[pc] = votes[c].first;
            }
        }
    }
    return shifts;
}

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
    for (const auto& p : frame_a) in_a[key_of(p)].push_back(&p);
    const std::unordered_map<std::uint32_t, InputShift> shifts = find_input_shifts(frame_a, frame_b, in_a);
    // The same input by any code site. The ground projects one point at
    // several sites, and A may have drawn it at only one of them.
    InputsOfA any_site_a;
    any_site_a.reserve(frame_a.size());
    for (const auto& p : frame_a) any_site_a[{0, p.vxy, p.vz & 0xffffu}].push_back(&p);

    // Where each projection of B was in A, or nothing.
    constexpr std::uint64_t none = std::numeric_limits<std::uint64_t>::max();
    std::unordered_map<std::uint32_t, std::uint64_t> target_by_sxy;
    target_by_sxy.reserve(frame_b.size());
    constexpr std::uint64_t ambiguous = none - 1;
    std::unordered_map<std::uint32_t, std::vector<std::uint32_t>> places_by_sxy;
    for (const auto& p : frame_b) {
        std::uint64_t target = none;
        const std::vector<const GteProjection*>* candidates = nullptr;
        const auto lookup = [&](const InputsOfA& inputs, const InputKey& key) {
            const auto found = inputs.find(key);
            if (found != inputs.end()) candidates = &found->second;
        };
        // A site whose origin moved uses the shifted input only. Its
        // unshifted input may be another point of A.
        InputKey key = key_of(p);
        const auto shift = shifts.find(p.pc);
        if (shift != shifts.end()) key = shifted(key, shift->second);
        lookup(in_a, key);
        if (!candidates) lookup(any_site_a, {0, key.vxy, key.vz});
        if (candidates) {
            const GteProjection* best = nullptr;
            std::int64_t best_distance = std::numeric_limits<std::int64_t>::max();
            for (const GteProjection* a : *candidates) {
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
        // Two points a pixel or two apart in A that round to one pixel
        // in B agree well enough. Otherwise every place in A is kept, and
        // the primitive that uses the position chooses below.
        if (target < ambiguous) {
            auto& places = places_by_sxy[p.sxy];
            if (std::find(places.begin(), places.end(), std::uint32_t(target)) == places.end())
                places.push_back(std::uint32_t(target));
        }
        const auto [slot, inserted] = target_by_sxy.emplace(p.sxy, target);
        if (!inserted && slot->second != target) {
            const bool close = slot->second < ambiguous && target < ambiguous &&
                               std::abs(low(std::uint32_t(slot->second)) - low(std::uint32_t(target))) <= 2 &&
                               std::abs(high(std::uint32_t(slot->second)) - high(std::uint32_t(target))) <= 2;
            if (!close) slot->second = ambiguous;
        }
    }

    std::vector<std::size_t> offsets;
    std::vector<FrameBlendMove> pending;
    std::vector<std::size_t> undecided;
    // How far, in pixels per axis summed, a chosen place may move unlike
    // the primitive's other corners.
    constexpr long choice_tolerance = 16;
    // Positions held back on a primitive that did not move, by stream index.
    std::vector<std::size_t> held;
    // Where each primitive that stays begins in held.
    std::vector<std::size_t> held_primitives;
    // Screen XY of B that a moved primitive carries back to A.
    std::unordered_map<std::uint32_t, std::uint32_t> moved_xy;
    for (std::size_t i = 0; i < blend.words.size();) {
        const std::size_t length = gp0_command_words(blend.words.data() + i, blend.words.size() - i);
        if (length == 0 || length > blend.words.size() - i) break;
        position_words(blend.words.data() + i, length, offsets);
        if (!offsets.empty()) {
            ++blend.primitives;
            pending.clear();
            undecided.clear();
            bool movable = true;
            long dx = 0, dy = 0;
            for (const std::size_t offset : offsets) {
                const std::uint32_t xy = blend.words[i + offset];
                const auto found = target_by_sxy.find(xy);
                if (found != target_by_sxy.end() && found->second == ambiguous) {
                    undecided.push_back(offset);
                    continue;
                }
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
                dx += low(a) - low(xy);
                dy += high(a) - high(xy);
            }
            // A position several points share, such as a ground vertex
            // behind a model's, takes the place in A that moves most like
            // the primitive's other corners.
            if (movable && !undecided.empty()) {
                if (pending.empty()) {
                    movable = false;
                }
                const long n = long(pending.size());
                for (std::size_t u = 0; movable && u < undecided.size(); ++u) {
                    const std::uint32_t xy = blend.words[i + undecided[u]];
                    long best = std::numeric_limits<long>::max();
                    std::uint32_t place = 0;
                    for (const std::uint32_t a : places_by_sxy[xy]) {
                        const long ex = (low(a) - low(xy)) * n - dx, ey = (high(a) - high(xy)) * n - dy;
                        const long error = std::labs(ex) + std::labs(ey);
                        if (error < best) {
                            best = error;
                            place = a;
                        }
                    }
                    if (best > choice_tolerance * n || std::abs(low(place) - low(xy)) > max_shift ||
                        std::abs(high(place) - high(xy)) > max_shift) {
                        movable = false;
                        break;
                    }
                    pending.push_back({i + undecided[u], low(place), high(place), low(xy), high(xy)});
                }
            }
            if (movable) {
                ++blend.moved;
                for (const auto& move : pending)
                    moved_xy.emplace(blend.words[move.word], std::uint32_t(std::uint16_t(move.ax)) |
                                                                 std::uint32_t(std::uint16_t(move.ay)) << 16);
                blend.moves.insert(blend.moves.end(), pending.begin(), pending.end());
            } else {
                held_primitives.push_back(held.size());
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
    // A corner that no projection placed, such as a point the game made
    // between two projected ones, follows the corners around it. One
    // screen XY gets one motion, the mean over every primitive that has
    // it, so neighbours that share it stay joined.
    struct Motion {
        long dx = 0, dy = 0, count = 0;
    };
    std::unordered_map<std::uint32_t, Motion> inferred;
    held_primitives.push_back(held.size());
    for (std::size_t p = 0; p + 1 < held_primitives.size(); ++p) {
        const std::size_t first = held_primitives[p], last = held_primitives[p + 1];
        long dx = 0, dy = 0, moving = 0;
        for (std::size_t h = first; h < last; ++h) {
            const std::uint32_t xy = blend.words[held[h]];
            const auto found = moved_xy.find(xy);
            if (found == moved_xy.end()) continue;
            dx += low(found->second) - low(xy);
            dy += high(found->second) - high(xy);
            ++moving;
        }
        const long corners = long(last - first);
        if (moving < 2 || moving == corners || moving * 2 < corners) continue;
        for (std::size_t h = first; h < last; ++h) {
            const std::uint32_t xy = blend.words[held[h]];
            if (moved_xy.count(xy) != 0) continue;
            Motion& motion = inferred[xy];
            motion.dx += dx * 1000 / moving;
            motion.dy += dy * 1000 / moving;
            ++motion.count;
        }
    }
    for (const std::size_t word : held) {
        const std::uint32_t xy = blend.words[word];
        const auto found = inferred.find(xy);
        if (found == inferred.end()) continue;
        const Motion& motion = found->second;
        const long dx = std::lround(double(motion.dx) / (1000.0 * double(motion.count)));
        const long dy = std::lround(double(motion.dy) / (1000.0 * double(motion.count)));
        if (std::abs(dx) > max_shift || std::abs(dy) > max_shift) continue;
        blend.moves.push_back({word, std::int16_t(low(xy) + dx), std::int16_t(high(xy) + dy), low(xy), high(xy)});
        ++blend.inferred;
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

std::bitset<512> batch_draw_rows(const std::vector<std::uint32_t>& words) {
    // E3 and E4 hold X in bits 0 to 9 and Y in bits 10 to 18. See psx-spx,
    // GPU rendering attributes.
    struct Area {
        unsigned top = 0, bottom = 511;
        std::size_t words = 0;
    };
    std::vector<Area> areas;
    unsigned top = 0, bottom = 511;
    std::bitset<512> rows;
    for (std::size_t i = 0; i < words.size();) {
        const std::size_t length = gp0_command_words(words.data() + i, words.size() - i);
        if (length == 0) break;
        const unsigned op = words[i] >> 24;
        if (op == 0xe3u || op == 0xe4u) {
            const unsigned y = (words[i] >> 10) & 511u;
            if (op == 0xe3u) top = y;
            else bottom = y;
        } else if (op == 0x02u || (op >= 0x20u && op < 0xe0u)) {
            // A fill ignores the drawing area, but a game sets the area
            // of the part it is about to clear.
            auto area = std::find_if(areas.begin(), areas.end(), [&](const Area& known) {
                return known.top == top && known.bottom == bottom;
            });
            if (area == areas.end()) area = areas.insert(areas.end(), Area{top, bottom, 0});
            area->words += length;
        }
        i += length;
    }
    const Area* largest = nullptr;
    for (const auto& area : areas)
        if (!largest || area.words > largest->words) largest = &area;
    if (largest)
        for (unsigned y = largest->top; y <= largest->bottom && y < 512u; ++y) rows.set(y);
    return rows;
}

}  // namespace am3d::platform
