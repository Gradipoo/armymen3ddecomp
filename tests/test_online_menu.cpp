// SPDX-License-Identifier: GPL-3.0-or-later
// Disc-free check of the Online entry objects. The words planted here are
// the USA 2 Players screen layout recorded in
// docs/research/re/two-player-menu-objects.md, not bytes from the disc.
#include "online_menu.hpp"

#include <cstdio>
#include <cstring>
#include <vector>

using namespace am3d::recomp;

namespace {

int fail(int code, const char* what) {
    std::fprintf(stderr, "test_online_menu: %s\n", what);
    return code;
}

std::uint32_t word(const std::vector<std::uint8_t>& ram, std::uint32_t address) {
    std::uint32_t value = 0;
    std::memcpy(&value, ram.data() + (address & 0x1fffffffu), 4);
    return value;
}

void put(std::vector<std::uint8_t>& ram, std::uint32_t address, std::uint32_t value) {
    std::memcpy(ram.data() + (address & 0x1fffffffu), &value, 4);
}

std::uint8_t byte(const std::vector<std::uint8_t>& ram, std::uint32_t address) {
    return ram[address & 0x1fffffffu];
}

void plant_original(std::vector<std::uint8_t>& ram) {
    const std::uint32_t screen = 0x800b4324u;
    const std::uint32_t words[] = {
        0x8005e908u, 0x8005e930u, 0x8009f824u, 0, 0, 0x03020000u,
        0x00000001u, 1, 0x800c38a0u, 0x80028fb4u, 0, 0, 0x800b4510u,
        0x00a00001u, 3, 0x800c3900u, 0, 0, 0, 0x800b465cu,
        0xfec00001u, 0, 0x800c38f4u, 0, 0, 0, 0,
    };
    for (std::uint32_t i = 0; i < sizeof words / sizeof words[0]; ++i) put(ram, screen + i * 4, words[i]);
    put(ram, 0x800b4020u, screen);
}

std::uint32_t item(std::uint32_t screen, std::uint32_t index) { return screen + 0x18u + index * 28u; }

// Stands in for FUN_8005e930: a card with a save, so 2 rows are selectable.
void card_with_save(CPU* c) { am3d_sb(c, 0x800b433au, 2); }

}  // namespace

int main() {
    std::vector<std::uint8_t> ram(2 * 1024 * 1024);
    if (install_online_menu(ram.data())) return fail(1, "installed over an empty image");
    plant_original(ram);
    put(ram, kOnlineMenuBase + 0x40u, 1);
    if (install_online_menu(ram.data())) return fail(2, "installed over a used region");
    put(ram, kOnlineMenuBase + 0x40u, 0);
    const auto before = ram;
    if (!install_online_menu(ram.data())) return fail(3, "refused the USA layout");

    // The original screen is unchanged. The main menu points at the copy.
    if (std::memcmp(ram.data() + 0xb4324u, before.data() + 0xb4324u, 0x6c) != 0)
        return fail(4, "original 2 Players screen changed");
    if (word(ram, 0x800b4020u) != kTwoPlayersCopy) return fail(5, "main menu not redirected");

    // Copy: same value word, 4 rows, one more selectable than the original.
    if (word(ram, kTwoPlayersCopy + 8) != 0x8009f824u) return fail(6, "copy value word");
    if (byte(ram, kTwoPlayersCopy + 0x16) != 3 || byte(ram, kTwoPlayersCopy + 0x17) != 4)
        return fail(7, "copy counts");
    if (word(ram, item(kTwoPlayersCopy, 0) + 8) != 0x800c38a0u ||
        word(ram, item(kTwoPlayersCopy, 0) + 0x18) != 0x800b4510u)
        return fail(8, "New Game row");
    const std::uint32_t online = item(kTwoPlayersCopy, 1);
    if (word(ram, online) != 0x00a00001u || word(ram, online + 4) != 1 ||
        word(ram, online + 0x18) != kOnlineScreen ||
        std::strcmp(reinterpret_cast<const char*>(ram.data() + (word(ram, online + 8) & 0x1fffffffu)),
                    "Online") != 0)
        return fail(9, "Online row");
    if (word(ram, item(kTwoPlayersCopy, 2)) != 0x01400001u ||
        word(ram, item(kTwoPlayersCopy, 2) + 8) != 0x800c3900u ||
        word(ram, item(kTwoPlayersCopy, 2) + 0x18) != 0x800b465cu)
        return fail(10, "Load game row");
    if (word(ram, item(kTwoPlayersCopy, 3)) != 0xfec00001u ||
        word(ram, item(kTwoPlayersCopy, 3) + 8) != 0x800c38f4u)
        return fail(11, "title row");

    // Online screen: Host game 1, Join game 2, title.
    if (word(ram, kOnlineScreen) != 0 || word(ram, kOnlineScreen + 4) != 0 ||
        byte(ram, kOnlineScreen + 0x16) != 2 || byte(ram, kOnlineScreen + 0x17) != 3)
        return fail(12, "Online screen header");
    if (word(ram, item(kOnlineScreen, 0) + 0x14) != 1 || word(ram, item(kOnlineScreen, 1) + 0x14) != 2 ||
        word(ram, item(kOnlineScreen, 0) + 0x18) != 0 || word(ram, item(kOnlineScreen, 2) + 4) != 0)
        return fail(13, "Online rows");

    // Host functions through the runtime dispatcher.
    std::size_t count = 0;
    const Override* online_overrides = online_menu_overrides(&count);
    std::vector<Override> overrides(online_overrides, online_overrides + count);
    overrides.push_back({0x8005e930u, card_with_save});
    RuntimeConfig config{};
    config.overrides = overrides.data();
    config.override_count = overrides.size();
    configure_runtime(config);
    CPU cpu{};
    for (std::uint32_t at = 0x8000e000u; at < 0x8000e200u; at += 4) am3d_sw(&cpu, at, word(ram, at));
    am3d_sw(&cpu, 0x800b4338u, 0x03010000u);  // original: 1 selectable, no save
    am3d_sb(&cpu, kTwoPlayersCopy + 0x14, 3);
    am3d_dispatch(&cpu, word(ram, kTwoPlayersCopy + 4));
    if (am3d_lbu(&cpu, kTwoPlayersCopy + 0x16) != 3) return fail(14, "copy did not follow the card");
    if (am3d_lbu(&cpu, kTwoPlayersCopy + 0x14) != 2) return fail(15, "copy cursor not clamped");

    if (online_menu_choice() != OnlineChoice::none) return fail(16, "choice before confirm");
    am3d_sw(&cpu, 0x800d25e0u, kOnlineScreen);
    am3d_sb(&cpu, kOnlineScreen + 0x14, 1);
    am3d_dispatch(&cpu, word(ram, item(kOnlineScreen, 1) + 0x0c));
    if (online_menu_choice() != OnlineChoice::join) return fail(17, "Join game not chosen");
    reset_online_menu_choice();
    am3d_sb(&cpu, kOnlineScreen + 0x14, 0);
    am3d_dispatch(&cpu, word(ram, item(kOnlineScreen, 0) + 0x0c));
    if (online_menu_choice() != OnlineChoice::host) return fail(18, "Host game not chosen");

    std::puts("test_online_menu: ok");
    return 0;
}
