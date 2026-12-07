// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Absolute value. A negative input is subtracted from zero, so the minimum
// signed word stays the minimum signed word.
// See docs/research/re/function-batch-tier2.md.
std::int32_t call_8007fdcc(std::int32_t value);

}
