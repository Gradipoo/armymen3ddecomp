// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace am3d::exe {
void call_8003dd70(std::uint32_t a0, std::uint8_t const* bytes, std::uint32_t& a1, std::uint32_t& a2);
}
