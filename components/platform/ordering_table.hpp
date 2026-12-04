// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <unordered_set>
#include <vector>

namespace am3d::platform {

inline constexpr std::uint32_t ordering_table_end = 0x00ffffffu;

// The tag stores a word count in its high byte and a guest byte address
// in the remaining bits. ReadWord takes a checked RAM word index.
template <typename ReadWord>
bool read_ordering_table(std::uint32_t link, std::size_t ram_words, ReadWord read_word,
                         std::vector<std::uint32_t>& stream) {
    constexpr std::size_t max_nodes = 65536u;
    constexpr std::size_t max_payload_words = 262144u;
    std::unordered_set<std::uint32_t> seen;
    std::vector<std::uint32_t> payload;
    while (link != ordering_table_end) {
        const std::size_t index = link / 4u;
        if ((link & 3u) != 0u || index >= ram_words ||
            !seen.insert(link).second || seen.size() > max_nodes) {
            return false;
        }
        const std::uint32_t tag = read_word(index);
        const std::size_t count = tag >> 24;
        if (count > ram_words - index - 1u || count > max_payload_words - payload.size()) {
            return false;
        }
        for (std::size_t i = 0; i < count; ++i) {
            payload.push_back(read_word(index + 1u + i));
        }
        link = tag & ordering_table_end;
    }
    stream.swap(payload);
    return true;
}

}
