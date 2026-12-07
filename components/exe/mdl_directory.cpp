// SPDX-License-Identifier: GPL-3.0-or-later
#include "mdl_directory.hpp"

namespace am3d::exe {
namespace {

std::uint32_t read_u32(const std::uint8_t* p) {
    return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) |
           (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
}

}

bool read_mdl_directory(const std::uint8_t* bytes, std::size_t size, std::vector<MdlChunk>& out) {
    out.clear();
    if (bytes == nullptr || size < 4) {
        return false;
    }
    const std::uint32_t count = read_u32(bytes);
    if (count == 0 || count > 64) {
        return false;
    }
    const std::size_t directory = std::size_t(count) * 16u;
    if (size < directory + 4u) {
        return false;
    }
    std::size_t cursor = directory + 4u;
    out.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        MdlChunk chunk;
        const std::uint8_t* name = bytes + i * 16u + 4u;
        chunk.name.assign(reinterpret_cast<const char*>(name), 12);
        const auto end = chunk.name.find('\0');
        if (end != std::string::npos) {
            chunk.name.resize(end);
        }
        if (cursor + 4u > size) {
            out.clear();
            return false;
        }
        chunk.file_offset = static_cast<std::uint32_t>(cursor);
        chunk.payload_size = read_u32(bytes + cursor);
        if (cursor + 4u + chunk.payload_size > size) {
            out.clear();
            return false;
        }
        const std::uint8_t* payload = bytes + cursor + 4u;
        chunk.magic_ok = payload[0] == '3' && payload[1] == 'M' && payload[2] == 'D' && payload[3] == 'L';
        cursor += 4u + chunk.payload_size;
        out.push_back(chunk);
    }
    return cursor == size;
}

bool read_mdl_payload_header(const std::uint8_t* payload, std::size_t size, MdlPayloadHeader& out) {
    if (payload == nullptr || size < 24) {
        return false;
    }
    if (!(payload[0] == '3' && payload[1] == 'M' && payload[2] == 'D' && payload[3] == 'L')) {
        return false;
    }
    out.version = read_u32(payload + 4);
    out.count_a = read_u32(payload + 8);
    out.count_b = read_u32(payload + 12);
    out.scale = read_u32(payload + 16);
    out.section_offset = read_u32(payload + 20);
    return out.section_offset + 2 <= size;
}

}
