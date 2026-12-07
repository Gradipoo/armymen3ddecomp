// SPDX-License-Identifier: GPL-3.0-or-later
#include "gp0_commands.hpp"

#include <cstdint>
#include <cstdio>
#include <vector>

using namespace am3d::platform;

namespace {

int fail(int code, const char* what) {
    std::fprintf(stderr, "test_gp0_commands: %s\n", what);
    return code;
}

}  // namespace

int main() {
    // Draw mode, a flat triangle, a textured quad, a sprite, a fill.
    std::vector<std::uint32_t> stream = {0xe1000000u, 0x20ff0000u, 0, 0, 0,
                                         0x2c808080u, 0, 0, 0, 0, 0, 0, 0, 0,
                                         0x64808080u, 0, 0, 0x00100010u,
                                         0x02000000u, 0, 0x00100010u};
    if (gp0_command_words(stream.data() + 1, stream.size() - 1) != 4) return fail(1, "flat triangle");
    if (gp0_command_words(stream.data() + 5, stream.size() - 5) != 9) return fail(2, "textured quad");
    if (gp0_command_words(stream.data() + 14, stream.size() - 14) != 4) return fail(3, "sized sprite");
    if (gp0_upload_data_words(stream.data(), stream.size()) != 0) return fail(4, "no uploads");

    // A 512 by 240 CPU to VRAM transfer carries 61,440 data words after
    // its three command words, like the frontend backdrop.
    const std::size_t drawn = stream.size();
    stream.insert(stream.end(), {0xa0000000u, 0x00000000u, (240u << 16) | 512u});
    stream.resize(stream.size() + 61440u, 0x12345678u);
    stream.push_back(0x01000000u);
    if (gp0_command_words(stream.data() + drawn, stream.size() - drawn) != 61443)
        return fail(5, "upload length");
    if (gp0_upload_data_words(stream.data(), stream.size()) != 61440) return fail(6, "upload data");

    // An odd pixel count rounds up to a whole word. 0 means the full size.
    const std::uint32_t odd[] = {0xa0000000u, 0, (1u << 16) | 3u, 0, 0};
    if (gp0_upload_data_words(odd, 5) != 2) return fail(7, "odd width");
    const std::uint32_t full_header[] = {0xa0000000u, 0, 0};
    if (gp0_command_words(full_header, 3) != 3 + 1024u * 512u / 2u) return fail(8, "full size");

    // A cut transfer or an unterminated polyline stops the walk, and the
    // rest counts as commands.
    if (gp0_upload_data_words(full_header, 3) != 0) return fail(9, "cut transfer");
    const std::uint32_t line[] = {0x48000000u, 0, 0, 0};
    if (gp0_command_words(line, 4) != 0) return fail(10, "unterminated polyline");
    const std::uint32_t ended[] = {0x48000000u, 0, 0, 0x55555555u};
    if (gp0_command_words(ended, 4) != 4) return fail(11, "terminated polyline");
    return 0;
}
