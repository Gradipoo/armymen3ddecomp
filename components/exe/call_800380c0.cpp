// SPDX-License-Identifier: GPL-3.0-or-later
// Not retail-checked. One back edge walks the node list at 0x800a9fd0.
#include "call_800380c0.hpp"

namespace am3d::exe {

void call_800380c0(std::uint32_t index, std::uint32_t key, std::uint32_t first,
                   std::uint32_t second,
                   std::uint32_t (*load_word)(std::uint32_t address),
                   void (*store_word)(std::uint32_t address, std::uint32_t value),
                   std::uint32_t (*alloc_key_node)(),
                   std::uint32_t (*alloc_payload)()) {
    if (key == 0xfffffffeu) {
        return;
    }
    const std::uint32_t slot = call_800381b0_slot(index);
    std::uint32_t node = load_word(slot);
    if (node != 0u) {
        for (;;) {
            if (load_word(node) == key) {
                break;
            }
            node = load_word(node + 8u);
            if (node == 0u) {
                break;
            }
        }
    }
    if (node == 0u) {
        node = alloc_key_node();
        store_word(node, key);
        store_word(node + 4u, 0u);
        store_word(node + 8u, load_word(slot));
        store_word(slot, node);
    }
    const std::uint32_t payload = alloc_payload();
    store_word(payload, first);
    store_word(payload + 4u, second);
    store_word(payload + 8u, load_word(node + 4u));
    store_word(node + 4u, payload);
}

}
