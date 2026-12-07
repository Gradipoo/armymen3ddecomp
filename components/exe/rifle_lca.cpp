// SPDX-License-Identifier: GPL-3.0-or-later
#include "rifle_lca.hpp"

#include "call_80048398.hpp"
#include "mdl_directory.hpp"

#include <cctype>
#include <string>

namespace am3d::exe {
namespace {

std::uint32_t read_u32(const std::uint8_t* p) {
    return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) |
           (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
}

std::int16_t read_s16(const std::uint8_t* p) {
    return static_cast<std::int16_t>(p[0] | (p[1] << 8));
}

bool same_name(const std::string& name, const char* want) {
    for (std::size_t i = 0; want[i] != 0; ++i) {
        if (i >= name.size()) {
            return false;
        }
        const unsigned char a = static_cast<unsigned char>(name[i]);
        const unsigned char b = static_cast<unsigned char>(want[i]);
        if (std::tolower(a) != std::tolower(b)) {
            return false;
        }
    }
    return name.size() == std::char_traits<char>::length(want);
}

// FUN_800266c8: cursor = section + 12, then align from the section's
// first byte, then +32, +64, and +12.
bool clip_origin(const std::uint8_t* payload, std::size_t size, std::size_t& section,
                 std::size_t& cursor, std::uint8_t& byte_d) {
    if (payload == nullptr || size < 24) {
        return false;
    }
    section = read_u32(payload + 20);
    if (section + 13 > size) {
        return false;
    }
    const int byte = payload[section];
    const int aligned = byte - ((byte & 3) - 4);
    cursor = section + 12u + aligned + 32u + 64u + 12u;
    byte_d = payload[section + 6];
    return cursor < size;
}

std::size_t clip_span(std::size_t cursor, unsigned count, unsigned byte_d, unsigned stride) {
    const std::size_t data = cursor + 4u;
    const std::size_t block = (std::size_t(byte_d) + 8u) * stride;
    const std::size_t duration = data + std::size_t(count) * block;
    const std::size_t disp = duration + (std::size_t(count) - 1u) * 2u;
    std::size_t end = disp + (std::size_t(count) - 1u) * 8u;
    end += (4u - (end & 3u)) & 3u;
    return end - cursor;
}

}

bool read_lca_clip(const std::uint8_t* payload, std::size_t size, int ordinal, std::int32_t scale,
                   std::vector<AnimFrame80011da0>& frames, std::int32_t& count, LcaCursor* cursor) {
    frames.clear();
    count = 0;
    if (ordinal < 0) {
        return false;
    }
    std::size_t section = 0;
    std::size_t at = 0;
    std::uint8_t byte_d = 0;
    if (!clip_origin(payload, size, section, at, byte_d)) {
        return false;
    }
    for (int i = 0; i <= ordinal; ++i) {
        const std::size_t count_at = section + 12u + static_cast<std::size_t>(i);
        if (count_at >= size || at + 4u > size) {
            return false;
        }
        const unsigned clip_count = payload[count_at];
        if (clip_count < 2) {
            return false;
        }
        const unsigned stride = payload[at + 3] == 3 ? 6u : 4u;
        const std::size_t span = clip_span(at, clip_count, byte_d, stride);
        if (i < ordinal) {
            if (at + span > size) {
                return false;
            }
            at += span;
            continue;
        }
        const std::size_t data = at + 4u;
        const std::size_t block = (std::size_t(byte_d) + 8u) * stride;
        const std::size_t duration = data + std::size_t(clip_count) * block;
        const std::size_t disp = duration + (std::size_t(clip_count) - 1u) * 2u;
        const std::size_t need = disp + (std::size_t(clip_count) - 1u) * 8u;
        if (need > size) {
            return false;
        }
        frames.reserve(clip_count - 1u);
        for (unsigned k = 0; k + 1u < clip_count; ++k) {
            const std::int32_t raw_d = read_s16(payload + duration + k * 2u);
            const std::uint8_t* rec = payload + disp + k * 8u;
            AnimFrame80011da0 frame;
            frame.x = call_80048398_displacement(read_s16(rec), raw_d);
            frame.y = call_80048398_displacement(read_s16(rec + 2), raw_d);
            frame.z = call_80048398_displacement(read_s16(rec + 4), raw_d);
            frame.duration = call_80048398_duration(raw_d, scale);
            if (frame.duration <= 0) {
                return false;
            }
            frames.push_back(frame);
        }
        count = static_cast<std::int32_t>(clip_count);
        if (cursor != nullptr && at + 3u <= size) {
            cursor->mode = payload[at];
            cursor->at_e = payload[at + 1u];
            cursor->at_f = payload[at + 2u];
        }
        return true;
    }
    return false;
}

bool read_rifle_walk_clip(const std::uint8_t* mdl, std::size_t size,
                          std::vector<AnimFrame80011da0>& frames, std::int32_t& count,
                          LcaCursor* cursor) {
    std::vector<MdlChunk> chunks;
    if (!read_mdl_directory(mdl, size, chunks)) {
        return false;
    }
    for (const MdlChunk& chunk : chunks) {
        if (!same_name(chunk.name, "rifle.LCA") || !chunk.magic_ok) {
            continue;
        }
        const std::uint8_t* payload = mdl + chunk.file_offset + 4u;
        return read_lca_clip(payload, chunk.payload_size, 1, 0x20, frames, count, cursor);
    }
    return false;
}

}
