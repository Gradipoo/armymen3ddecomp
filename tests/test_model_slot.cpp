// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8002190c.hpp"

#include <cstdint>
#include <fstream>
#include <vector>

namespace {

constexpr std::uint32_t kLoad = 0x80010000u;
constexpr std::uint32_t kText = 0x800u;
constexpr std::uint32_t kSlots = 0x8009f170u;
constexpr std::uint32_t kRecords = 0x8009f310u;

std::uint32_t load_le(const std::uint8_t* src) {
    return static_cast<std::uint32_t>(src[0]) | (static_cast<std::uint32_t>(src[1]) << 8) |
           (static_cast<std::uint32_t>(src[2]) << 16) | (static_cast<std::uint32_t>(src[3]) << 24);
}

bool read_image(const char* path, std::uint32_t address, std::size_t size, std::vector<std::uint8_t>* out) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return false;
    }
    file.seekg(static_cast<std::streamoff>(kText + (address - kLoad)));
    out->resize(size);
    file.read(reinterpret_cast<char*>(out->data()), static_cast<std::streamsize>(size));
    return file.good();
}

}

int main() {
    // Image words at 0x8009f170. Live FUN_8006f19c a0 for this actor is the first word.
    const std::uint8_t slot0[] = {0x6c, 0x94, 0x06, 0x80, 0xcc, 0xe6, 0x06, 0x80,
                                  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    const am3d::exe::ModelSlotSubmit indexed = am3d::exe::call_8002190c(0, 1, slot0, sizeof slot0);
    if (indexed.model != 0x8006946cu || indexed.extra != 0x8006e6ccu) {
        return 1;
    }
    if (am3d::exe::call_8002190c(0, 0, slot0, sizeof slot0).model != 0) {
        return 1;
    }

    // Image record at 0x8009f310. Word +0x14 is the second live a0.
    const std::uint8_t record0[] = {0xc8, 0x00, 0x00, 0x00, 0xdb, 0x00, 0x00, 0x00, 0x00, 0x00,
                                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                    0x30, 0xd5, 0x06, 0x80, 0xec, 0xe9, 0x06, 0x80};
    const am3d::exe::ModelSlotSubmit side = am3d::exe::call_80021d48(3, 1, 0, record0, sizeof record0);
    if (side.model != 0x8006d530u || side.extra != 0x8006e9ecu) {
        return 1;
    }
    if (am3d::exe::call_80021d48(0, 1, 0, record0, sizeof record0).model != 0 ||
        am3d::exe::call_80021d48(3, 0, 0, record0, sizeof record0).model != 0) {
        return 1;
    }

    std::vector<std::uint8_t> image_slot;
    std::vector<std::uint8_t> image_record;
    if (read_image("build/disc/SLUS_004.91", kSlots, sizeof slot0, &image_slot) &&
        read_image("build/disc/SLUS_004.91", kRecords, sizeof record0, &image_record)) {
        if (load_le(image_slot.data()) != 0x8006946cu || load_le(image_record.data() + 0x14) != 0x8006d530u) {
            return 1;
        }
        const am3d::exe::ModelSlotSubmit from_file =
            am3d::exe::call_8002190c(0, 1, image_slot.data(), image_slot.size());
        const am3d::exe::ModelSlotSubmit side_file =
            am3d::exe::call_80021d48(3, 1, 0, image_record.data(), image_record.size());
        if (from_file.model != indexed.model || side_file.model != side.model) {
            return 1;
        }
    }
    return 0;
}
