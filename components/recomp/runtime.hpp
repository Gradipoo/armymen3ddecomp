// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "cpu.h"

#include <cstddef>
#include <cstdint>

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
  // When set with retail_startup, the INI-miss skip at 0x8005d374
  // runs FUN_800656f4 then FUN_8005ecb0 so mode 4 is live before
  // sprintf. During those calls the native card kernel reports
  // NewCard on Exist so FUN_80059de4 can return 7.
  bool two_player = false;
  // The map index, from 0, that the direct two-player entry plays. It is
  // stored at 0x8009f828, the value word of the original Choose Map, as
  // that screen's confirm FUN_8005eed4 does.
  std::uint32_t two_player_map = 0;
  // When set with retail_startup, the original frontend at 0x8005d374
  // runs instead of the direct-entry skip. The direct ALP1 name rewrite
  // and the two-player event and Continue patches are off, because the
  // frontend makes those choices itself.
  bool frontend = false;
  // Online full view. In the two-player match both peers draw each
  // player's view at full height with the single-player HUD, and only
  // shown_view (0 top, 1 bottom) is rasterized. See full_view.hpp.
  bool full_view = false;
  int shown_view = -1;
  bool native_interrupts = false;
  bool trace_gpu_display = false;
  // When set, each VBlank waits for a host credit. A nonzero entry lets
  // startup use the autonomous clock until that function is dispatched.
  bool host_paced_vsync = false;
  uint32_t host_pacing_entry = 0;
  // CPU and GPU speed in percent of the console's, 100 to 200. Above 100
  // every charged CPU cycle and GPU word takes less time, so the game loop
  // finishes in fewer VBlanks. VBlank, timer, CD and pad time do not
  // change. See docs/research/re/cpu-speed.md.
  uint32_t cpu_speed_percent = 100;
  // When set, log cycle and device counts from 0x80023d54 to 0x80024f08.
  const char *span_log_path = "";
  // When set, log GTE projections, screen XY stores and linked-list
  // submissions for gte_trace_lists submissions from gte_trace_first.
  // Diagnostic only. It does not change guest behavior.
  const char *gte_trace_path = "";
  // When set, each GTE projection is appended to gte_projections for the
  // host's frame blending. Presentation only.
  bool record_projections = false;
  unsigned gte_trace_first = 0;
  unsigned gte_trace_lists = 0;
};

// The pilot runs one guest per process. The tables and path outlive the guest.
void configure_runtime(const RuntimeConfig& options);

// Apply active-low input before starting the guest or while it is parked at
// an uncredited frame boundary. A credit begins the next guest interval.
void apply_host_pad(bool connected, uint16_t buttons);
void apply_host_pad2(bool connected, uint16_t buttons);
void credit_host_vsync(unsigned frames = 1);
bool host_vsync_wait_pending();
bool host_guest_stopped();
void mark_host_guest_stopped();
void request_host_stop();
// Returns true when the guest is waiting for a new credit, has stopped, or
// the host asked to stop. A credited wait is no longer an observable boundary.
// timeout_ms 0 waits without a deadline.
bool wait_host_frame_boundary(unsigned timeout_ms = 0);

// True while full view is on and the two-player match is running.
bool full_view_live();

// Host sound. At each VBlank the guest mixes that VBlank's share of
// 44,100 Hz stereo and passes it to the sink, on the guest thread.
// Output only: nothing in it reaches the game, so replays and online play
// stay in step. With no sink nothing is mixed.
using HostAudioSink = void (*)(const int16_t* frames, std::size_t count, void* user);
void set_host_audio_sink(HostAudioSink sink, void* user);
constexpr unsigned host_audio_rate = 44100;

} // namespace am3d::recomp
