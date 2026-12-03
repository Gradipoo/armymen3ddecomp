// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "runtime.hpp"

namespace am3d::recomp {

// Use this lookup in RuntimeConfig when linking the generated program.
CompiledFunction program_lookup(uint32_t address);

inline RuntimeConfig program_runtime_config() {
    RuntimeConfig config{};
    config.lookup = program_lookup;
    config.stop_on_unresolved = true;
    return config;
}

} // namespace am3d::recomp
