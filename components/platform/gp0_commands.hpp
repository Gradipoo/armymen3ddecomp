// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

namespace am3d::platform {

// GP0 command lengths from the public GPU command table:
// https://psx-spx.consoledev.net/graphicsprocessingunitgpu/

// Width or height of a VRAM transfer. 0 means the full 1024 or 512.
inline unsigned gp0_transfer_size(std::uint32_t encoded, unsigned mask) {
    return ((encoded - 1u) & mask) + 1u;
}

// Words in the command that starts at words[0], or 0 when the command
// runs past remaining (an unterminated polyline or a cut transfer).
inline std::size_t gp0_command_words(const std::uint32_t* words, std::size_t remaining) {
    const unsigned op = words[0] >> 24;
    switch (op >> 5) {
    case 0: return op == 2 ? 3 : 1;
    case 1: {
        const unsigned vertices = (op & 8) != 0 ? 4 : 3;
        return vertices * (1 + ((op & 4) != 0)) + ((op & 16) != 0 ? vertices : 1);
    }
    case 2: {
        const bool gouraud = (op & 16) != 0;
        const std::size_t fixed = gouraud ? 4 : 3;
        if ((op & 8) == 0) return fixed;
        for (std::size_t i = fixed; i < remaining; i += gouraud ? 2 : 1)
            if ((words[i] & 0xf000f000u) == 0x50005000u) return i + 1;
        return 0;
    }
    case 3: return 2 + ((op & 4) != 0) + ((op & 24) == 0);
    case 4: return 4;
    case 5:
        if (remaining < 3) return 0;
        return 3 + (std::size_t(gp0_transfer_size(words[2], 1023u)) *
                        gp0_transfer_size(words[2] >> 16, 511u) + 1) / 2;
    case 6: return 3;
    default: return 1;
    }
}

// Pixel data words of CPU to VRAM transfers (0xa0 to 0xbf) in a GP0
// stream, not counting their three command words. A stream that cannot
// be walked to its end counts the remainder as commands.
inline std::size_t gp0_upload_data_words(const std::uint32_t* words, std::size_t count) {
    std::size_t data = 0;
    for (std::size_t i = 0; i < count;) {
        const std::size_t length = gp0_command_words(words + i, count - i);
        if (length == 0 || length > count - i) break;
        if ((words[i] >> 29) == 5) data += length - 3;
        i += length;
    }
    return data;
}

}  // namespace am3d::platform
