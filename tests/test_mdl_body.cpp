// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_800587ac.hpp"
#include "call_80058908.hpp"
#include "mdl_directory.hpp"

#include <fstream>
#include <vector>

namespace {

bool load_file(const char* path, std::vector<std::uint8_t>& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return false;
    }
    in.seekg(0, std::ios::end);
    const auto n = in.tellg();
    if (n <= 0) {
        return false;
    }
    in.seekg(0);
    out.resize(static_cast<std::size_t>(n));
    in.read(reinterpret_cast<char*>(out.data()), n);
    return bool(in);
}

}

int main() {
    const std::uint8_t synthetic[] = {0x23, 0x00, 0x40, 0x00, 0xc8, 0xff};
    std::int16_t record[3] = {};
    if (!am3d::exe::call_800587ac(synthetic, sizeof synthetic, record)) {
        return 1;
    }
    if (record[0] != 35 || record[1] != 64 || record[2] != -56) {
        return 2;
    }
    if (am3d::exe::call_800587ac(synthetic, 5, record)) {
        return 3;
    }

    std::int32_t at_2c = 0;
    if (am3d::exe::call_80058908(0x1000, 0, 0, at_2c) != 85 + 0x154 || at_2c != 0) {
        return 4;
    }
    if (am3d::exe::call_80058908(0, -17, 0, at_2c) != -1 + 0x154 || at_2c != -17) {
        return 5;
    }
    if (am3d::exe::call_80058908(48, 32, 1, at_2c) != 1 + 0x154 || at_2c != 0) {
        return 6;
    }
    if (am3d::exe::call_80058908(-48, 16, 0, at_2c) != -1 + 1 + 0x154 || at_2c != 16) {
        return 7;
    }

    std::vector<std::uint8_t> file;
    const char* paths[] = {"disc/DATA/ALP1.MDL", "build/disc/DATA/ALP1.MDL"};
    bool opened = false;
    for (const char* path : paths) {
        if (load_file(path, file)) {
            opened = true;
            break;
        }
    }
    if (!opened) {
        return 0;
    }

    std::vector<am3d::exe::MdlChunk> chunks;
    if (!am3d::exe::read_mdl_directory(file.data(), file.size(), chunks)) {
        return 8;
    }
    const am3d::exe::MdlChunk* torso = nullptr;
    for (const am3d::exe::MdlChunk& chunk : chunks) {
        if (chunk.name == "TORSO.PAI") {
            torso = &chunk;
            break;
        }
    }
    if (torso == nullptr || torso->payload_size < 0x1e) {
        return 9;
    }
    const std::uint8_t* payload = file.data() + torso->file_offset + 4u;
    if (!am3d::exe::call_800587ac(payload + 0x18, torso->payload_size - 0x18, record)) {
        return 10;
    }
    if (record[0] != 35 || record[1] != 64 || record[2] != -56) {
        return 11;
    }
    if (!am3d::exe::call_800587ac(payload + 0x1e, torso->payload_size - 0x1e, record)) {
        return 12;
    }
    if (record[0] != 0 || record[1] != -29 || record[2] != 63) {
        return 13;
    }
    return 0;
}
