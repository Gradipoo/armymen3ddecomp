// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Cop2 rd 2 and rd 3. The byte expansion matches call_8007077c.
void call_800707dc(std::uint32_t command, std::uint32_t* rd2, std::uint32_t* rd3);

}
