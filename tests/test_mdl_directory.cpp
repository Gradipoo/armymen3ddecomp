// SPDX-License-Identifier: GPL-3.0-or-later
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
    const std::uint8_t synthetic[] = {
        2, 0, 0, 0, 'A', '.', 'P', 'A', 'I', 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 'B', '.', 'P', 'A', 'I', 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0,
        8, 0, 0, 0, '3', 'M', 'D', 'L', 1, 0, 0, 0,
        4, 0, 0, 0, '3', 'M', 'D', 'L',
    };
    std::vector<am3d::exe::MdlChunk> chunks;
    if (!am3d::exe::read_mdl_directory(synthetic, sizeof synthetic, chunks)) {
        return 1;
    }
    if (chunks.size() != 2 || chunks[0].name != "A.PAI" || chunks[1].payload_size != 4 ||
        !chunks[0].magic_ok) {
        return 2;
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
    if (!am3d::exe::read_mdl_directory(file.data(), file.size(), chunks) || chunks.size() != 24) {
        return 3;
    }
    if (chunks[0].name != "DEFAULT.PAI" || chunks[4].name != "TORSO.PAI" ||
        chunks[4].payload_size != 0x1e4u || !chunks[7].magic_ok || chunks[7].name != "LLEG.PAI") {
        return 4;
    }
    return 0;
}
