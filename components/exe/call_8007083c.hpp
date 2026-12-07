// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Cop2 rd 4 and rd 5. The byte expansion matches call_8007077c.
void call_8007083c(std::uint32_t command, std::uint32_t* rd4, std::uint32_t* rd5);

}
