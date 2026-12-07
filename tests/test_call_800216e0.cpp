// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_800216e0.hpp"

#include <cstdint>
#include <map>

namespace {

std::map<std::uint32_t, std::uint32_t> words;
int ofy_calls = 0;

std::uint32_t load_word(std::uint32_t address) { return words[address]; }

void store_word(std::uint32_t address, std::uint32_t value) { words[address] = value; }

void set_geom_offset(std::uint32_t, std::uint32_t) { ofy_calls += 1; }

}

int main() {
    if (am3d::exe::geom_ofy_primary_80021874(3u) != 0xd2u) {
        return 1;
    }
    if (am3d::exe::geom_ofy_primary_80021874(4u) != 0x5au) {
        return 2;
    }
    if (am3d::exe::geom_ofy_secondary_80021cf0(3u, 0xdbu) != 0xdbu) {
        return 3;
    }
    if (am3d::exe::geom_ofy_secondary_80021cf0(4u, 0xdbu) != 0x63u) {
        return 4;
    }

    words[am3d::exe::kSubmitScene] = 0x80040000u;
    words[0x800400c0u] = 1u;
    am3d::exe::GuestMem800216e0 mem{load_word, store_word};
    ofy_calls = 0;
    am3d::exe::call_800216e0(0x80050000u, 0u, mem, set_geom_offset);
    if (ofy_calls != 0) {
        return 5;
    }
    return 0;
}
