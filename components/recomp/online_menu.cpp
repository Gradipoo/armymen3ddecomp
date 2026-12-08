// SPDX-License-Identifier: GPL-3.0-or-later
#include "online_menu.hpp"

#include <atomic>
#include <cstring>
#include <string_view>

namespace am3d::recomp {
namespace {

// Offsets and addresses: docs/research/re/two-player-menu-objects.md.
constexpr std::uint32_t kMenuState = 0x800d25e0u;      // current screen
constexpr std::uint32_t kTwoPlayers = 0x800b4324u;     // original 2 Players screen
constexpr std::uint32_t kMainTwoPlayersNext = 0x800b4020u;
constexpr std::uint32_t kTwoPlayersEnter = 0x8005e908u;
constexpr std::uint32_t kTwoPlayersFrame = 0x8005e930u;
constexpr std::uint32_t kTwoPlayersValue = 0x8009f824u;
constexpr std::uint32_t kChooseMap = 0x800b4510u;      // original New Game Choose Map
constexpr std::uint32_t kChooseMapEnter = 0x8005ec24u;
constexpr std::uint32_t kChooseMapValue = 0x8009f828u;  // map index
constexpr std::uint32_t kChooseMapConfirm = 0x8005eed4u;
constexpr std::uint32_t kChooseMapItems = 11u;          // ten map rows and the title
constexpr std::uint32_t kChooseMapRows = 10u;

constexpr std::uint32_t kScreenEnter = 0x00u;
constexpr std::uint32_t kScreenFrame = 0x04u;
constexpr std::uint32_t kScreenValue = 0x08u;
constexpr std::uint32_t kScreenCursor = 0x14u;      // byte
constexpr std::uint32_t kScreenSelectable = 0x16u;  // byte
constexpr std::uint32_t kScreenItemCount = 0x17u;   // byte
constexpr std::uint32_t kScreenItems = 0x18u;
constexpr std::uint32_t kItemSize = 28u;

constexpr std::uint32_t kItemPosition = 0x00u;
constexpr std::uint32_t kItemType = 0x04u;
constexpr std::uint32_t kItemLabel = 0x08u;
constexpr std::uint32_t kItemFunction = 0x0cu;
constexpr std::uint32_t kItemValue = 0x14u;
constexpr std::uint32_t kItemNext = 0x18u;

constexpr std::uint32_t kTypeTitle = 0u;
constexpr std::uint32_t kTypeSelectable = 1u;
constexpr std::uint32_t kRowStep = 0xa0u;
// Every row of the original screen uses x 1. Titles sit at y -320.
constexpr std::uint32_t kRow0 = 0x00000001u;
constexpr std::uint32_t kTitleRow = 0xfec00001u;

// The labels and host functions after the two screens. A host function
// address is never code. The runtime dispatches it to an override.
constexpr std::uint32_t kLabels = kOnlineMenuBase + 0x180u;
constexpr std::uint32_t kCopyEnter = kOnlineMenuBase + 0x1f0u;
constexpr std::uint32_t kCopyFrame = kOnlineMenuBase + 0x1f4u;
constexpr std::uint32_t kOnlineConfirm = kOnlineMenuBase + 0x1f8u;
constexpr std::uint32_t kMapEnter = kOnlineMenuBase + 0x1fcu;
constexpr std::uint32_t kMapConfirm = kChooseMapCopy + kScreenItems + kChooseMapItems * kItemSize;
constexpr std::uint32_t kOnlineMenuEnd = kMapConfirm + 4u;

std::atomic<std::uint32_t> choice{0};
std::atomic<std::uint32_t> map{0};

std::uint32_t physical(std::uint32_t address) { return address & 0x1fffffffu; }

std::uint32_t read_word(const std::uint8_t* ram, std::uint32_t address) {
    const std::uint8_t* p = ram + physical(address);
    return std::uint32_t(p[0]) | std::uint32_t(p[1]) << 8 | std::uint32_t(p[2]) << 16 |
           std::uint32_t(p[3]) << 24;
}

void write_word(std::uint8_t* ram, std::uint32_t address, std::uint32_t value) {
    std::uint8_t* p = ram + physical(address);
    p[0] = std::uint8_t(value);
    p[1] = std::uint8_t(value >> 8);
    p[2] = std::uint8_t(value >> 16);
    p[3] = std::uint8_t(value >> 24);
}

std::uint32_t item(std::uint32_t screen, std::uint32_t index) {
    return screen + kScreenItems + index * kItemSize;
}

void copy_item(std::uint8_t* ram, std::uint32_t from, std::uint32_t to, std::uint32_t position) {
    std::memcpy(ram + physical(to), ram + physical(from), kItemSize);
    write_word(ram, to + kItemPosition, position);
}

void write_item(std::uint8_t* ram, std::uint32_t at, std::uint32_t position, std::uint32_t type,
                std::uint32_t label, std::uint32_t function, std::uint32_t value) {
    std::memset(ram + physical(at), 0, kItemSize);
    write_word(ram, at + kItemPosition, position);
    write_word(ram, at + kItemType, type);
    write_word(ram, at + kItemLabel, label);
    write_word(ram, at + kItemFunction, function);
    write_word(ram, at + kItemValue, value);
}

std::uint32_t write_label(std::uint8_t* ram, std::uint32_t& at, std::string_view text) {
    const std::uint32_t start = at;
    std::memcpy(ram + physical(at), text.data(), text.size());
    ram[physical(at) + text.size()] = 0;
    at += std::uint32_t(text.size() + 4u) & ~3u;
    return start;
}

// FUN_8005e930 stores the selectable count into the original screen by
// absolute address. The copy has one more row, Online, above Load game.
void sync_copy(CPU* c) {
    const std::uint32_t selectable = am3d_lbu(c, kTwoPlayers + kScreenSelectable) + 1u;
    am3d_sb(c, kTwoPlayersCopy + kScreenSelectable, selectable);
    if (am3d_lbu(c, kTwoPlayersCopy + kScreenCursor) >= selectable) {
        am3d_sb(c, kTwoPlayersCopy + kScreenCursor, selectable - 1u);
    }
}

void copy_enter(CPU* c) {
    am3d_dispatch(c, kTwoPlayersEnter);
    sync_copy(c);
}

void copy_frame(CPU* c) {
    am3d_dispatch(c, kTwoPlayersFrame);
    sync_copy(c);
}

std::uint32_t confirmed_value(CPU* c) {
    const std::uint32_t screen = am3d_lw(c, kMenuState);
    const std::uint32_t row = am3d_lbu(c, screen + kScreenCursor);
    return am3d_lw(c, item(screen, row) + kItemValue);
}

// Confirm on Join game. The row's value is the choice.
void online_confirm(CPU* c) { choice.store(confirmed_value(c)); }

// The original enter FUN_8005ec24 names the rows of the original Choose
// Map from the INI map names and stores how many there are. The copy
// takes the same names and count.
void map_enter(CPU* c) {
    am3d_dispatch(c, kChooseMapEnter);
    for (std::uint32_t row = 0; row < kChooseMapRows; ++row) {
        am3d_sw(c, item(kChooseMapCopy, row) + kItemLabel,
                am3d_lw(c, item(kChooseMap, row) + kItemLabel));
    }
    am3d_sb(c, kChooseMapCopy + kScreenSelectable, am3d_lbu(c, kChooseMap + kScreenSelectable));
}

// Confirm on a map row. The row's value is the map index. Hosting starts.
void map_confirm(CPU* c) {
    map.store(confirmed_value(c));
    choice.store(std::uint32_t(OnlineChoice::host));
}

const Override kOverrides[] = {
    {kCopyEnter, copy_enter},
    {kCopyFrame, copy_frame},
    {kOnlineConfirm, online_confirm},
    {kMapEnter, map_enter},
    {kMapConfirm, map_confirm},
};

}  // namespace

bool install_online_menu(std::uint8_t* ram) {
    const auto original = [&](std::uint32_t index, std::uint32_t label) {
        return read_word(ram, item(kTwoPlayers, index) + kItemLabel) == label;
    };
    if (read_word(ram, kTwoPlayers + kScreenEnter) != kTwoPlayersEnter ||
        read_word(ram, kTwoPlayers + kScreenFrame) != kTwoPlayersFrame ||
        read_word(ram, kTwoPlayers + kScreenValue) != kTwoPlayersValue ||
        ram[physical(kTwoPlayers + kScreenItemCount)] != 3u ||
        !original(0, 0x800c38a0u) || !original(1, 0x800c3900u) || !original(2, 0x800c38f4u) ||
        read_word(ram, kMainTwoPlayersNext) != kTwoPlayers) {
        return false;
    }
    if (read_word(ram, kChooseMap + kScreenEnter) != kChooseMapEnter ||
        read_word(ram, kChooseMap + kScreenValue) != kChooseMapValue ||
        ram[physical(kChooseMap + kScreenItemCount)] != kChooseMapItems) {
        return false;
    }
    for (std::uint32_t row = 0; row < kChooseMapRows; ++row) {
        if (read_word(ram, item(kChooseMap, row) + kItemFunction) != kChooseMapConfirm ||
            read_word(ram, item(kChooseMap, row) + kItemValue) != row) {
            return false;
        }
    }
    for (std::uint32_t at = kOnlineMenuBase; at < kOnlineMenuEnd; at += 4) {
        if (read_word(ram, at) != 0u) return false;
    }

    std::uint32_t labels = kLabels;
    const std::uint32_t online = write_label(ram, labels, "Online");
    const std::uint32_t host = write_label(ram, labels, "Host game");
    const std::uint32_t join = write_label(ram, labels, "Join game");

    // 2 Players copy: New Game, Online, Load game, title.
    std::memcpy(ram + physical(kTwoPlayersCopy), ram + physical(kTwoPlayers), kScreenItems);
    write_word(ram, kTwoPlayersCopy + kScreenEnter, kCopyEnter);
    write_word(ram, kTwoPlayersCopy + kScreenFrame, kCopyFrame);
    ram[physical(kTwoPlayersCopy + kScreenCursor)] = 0;
    ram[physical(kTwoPlayersCopy + kScreenSelectable)] =
        std::uint8_t(ram[physical(kTwoPlayers + kScreenSelectable)] + 1u);
    ram[physical(kTwoPlayersCopy + kScreenItemCount)] = 4;
    copy_item(ram, item(kTwoPlayers, 0), item(kTwoPlayersCopy, 0), kRow0);
    write_item(ram, item(kTwoPlayersCopy, 1), kRow0 + (kRowStep << 16), kTypeSelectable, online, 0,
               0);
    write_word(ram, item(kTwoPlayersCopy, 1) + kItemNext, kOnlineScreen);
    copy_item(ram, item(kTwoPlayers, 1), item(kTwoPlayersCopy, 2), kRow0 + (2 * kRowStep << 16));
    copy_item(ram, item(kTwoPlayers, 2), item(kTwoPlayersCopy, 3), kTitleRow);

    // Online: Host game, Join game, title. No enter or per-frame function.
    // Host game leads to the Choose Map copy. Join game ends the menus.
    std::memset(ram + physical(kOnlineScreen), 0, kScreenItems);
    ram[physical(kOnlineScreen + kScreenSelectable)] = 2;
    ram[physical(kOnlineScreen + kScreenItemCount)] = 3;
    write_item(ram, item(kOnlineScreen, 0), kRow0, kTypeSelectable, host, 0,
               std::uint32_t(OnlineChoice::host));
    write_word(ram, item(kOnlineScreen, 0) + kItemNext, kChooseMapCopy);
    write_item(ram, item(kOnlineScreen, 1), kRow0 + (kRowStep << 16), kTypeSelectable, join,
               kOnlineConfirm, std::uint32_t(OnlineChoice::join));
    write_item(ram, item(kOnlineScreen, 2), kTitleRow, kTypeTitle, online, 0, 0);

    // Choose Map copy: the original rows and title, with host functions
    // for enter and confirm.
    std::memcpy(ram + physical(kChooseMapCopy), ram + physical(kChooseMap),
                kScreenItems + kChooseMapItems * kItemSize);
    write_word(ram, kChooseMapCopy + kScreenEnter, kMapEnter);
    for (std::uint32_t row = 0; row < kChooseMapRows; ++row) {
        write_word(ram, item(kChooseMapCopy, row) + kItemFunction, kMapConfirm);
    }

    write_word(ram, kMainTwoPlayersNext, kTwoPlayersCopy);
    reset_online_menu_choice();
    return true;
}

const Override* online_menu_overrides(std::size_t* count) {
    *count = sizeof kOverrides / sizeof kOverrides[0];
    return kOverrides;
}

OnlineChoice online_menu_choice() { return OnlineChoice(choice.load()); }

std::uint32_t online_menu_map() { return map.load(); }

void reset_online_menu_choice() {
    choice.store(0);
    map.store(0);
}

}  // namespace am3d::recomp
