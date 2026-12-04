// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "cpu.h"

#include <cstddef>

namespace am3d::recomp {

using CompiledFunction = void (*)(CPU *);
using FunctionLookup = CompiledFunction (*)(uint32_t);

struct Override {
  uint32_t address;
  CompiledFunction function;
};

struct RuntimeConfig {
  FunctionLookup lookup = nullptr;
  const Override *overrides = nullptr;
  std::size_t override_count = 0;
  bool (*boundary_watch)(uint32_t) = nullptr;
  const char *unresolved_path = "";
  bool stop_on_unresolved = false;
  bool native_libgpu = false;
  int instruction_limit = 1000000;
  int dispatch_limit = 0;
  bool retail_startup = false;
  bool native_interrupts = false;
  bool trace_gpu_display = false;
};

// The pilot runs one guest per process. The tables and path outlive the guest.
void configure_runtime(const RuntimeConfig& options);

} // namespace am3d::recomp
