// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace am3d::exe {

// One named chunk in DATA/ALP1.MDL. The payload begins with the four
// bytes 3MDL. The body after that header is not expanded here.
struct MdlChunk {
    std::string name;
    std::uint32_t file_offset = 0;
    std::uint32_t payload_size = 0;
    bool magic_ok = false;
};

// 24 directory slots of 16 bytes, then 4 pad bytes, then each chunk as
// a size word followed by that many payload bytes.
bool read_mdl_directory(const std::uint8_t* bytes, std::size_t size, std::vector<MdlChunk>& out);

// The 24 bytes at the start of a payload. counts and section_offset are
// the fields that every body part in ALP1.MDL carries. The bytes after
// section_offset are not expanded here.
struct MdlPayloadHeader {
    std::uint32_t version = 0;
    std::uint32_t count_a = 0;
    std::uint32_t count_b = 0;
    std::uint32_t scale = 0;
    std::uint32_t section_offset = 0;
};

bool read_mdl_payload_header(const std::uint8_t* payload, std::size_t size, MdlPayloadHeader& out);

}
