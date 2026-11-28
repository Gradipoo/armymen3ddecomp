// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Word at record+28, then the word 24 bytes into that pointer, arithmetic
// shift right by 10. Callee of FUN_80023c18. See
// docs/research/re/function-batch.md.
std::int32_t call_80033954(std::uint32_t record,
                            std::uint32_t (*load_word)(std::uint32_t address));

}
