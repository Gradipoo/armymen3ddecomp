// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::net {

// Version 5: the hash covers every file under DATA, MISSION.INI and the
// executable, and Join takes the host's map. Versions 3 and 4 hashed the
// TXT and MAP files of the five maps, versions 1 and 2 those of MUL1.
constexpr std::uint32_t kLockstepVersion = 5u;
// Full view draws both views at full height, which changes the game's
// timing, so a full-view peer only plays another full-view peer.
constexpr std::uint32_t kLockstepFullViewVersion = 6u;
// A peer that sends this map takes the other peer's map.
constexpr std::uint32_t kLockstepAnyMap = 0xffffffffu;

// Bind bind_host (default 127.0.0.1) and listen. port 0 picks ephemeral.
// Returns a listen fd, or -1.
int lockstep_listen(std::uint16_t *port, const char *bind_host = nullptr);
int lockstep_accept(int listen_fd);
int lockstep_connect(const char *host, std::uint16_t port);

// accept, waiting at most timeout_ms. Returns the peer fd, -2 when no
// peer arrived in time, or -1 on error.
int lockstep_accept_wait(int listen_fd, int timeout_ms);
// connect, giving up after timeout_ms. Returns the fd, or -1.
int lockstep_connect_wait(const char *host, std::uint16_t port, int timeout_ms);

// Exchange version, map index, and a 32-byte hash.
// Returns 0 when they match, 1 hash mismatch, 2 version mismatch,
// 3 map mismatch, or -1 on I/O.
int lockstep_handshake(int fd, std::uint32_t version, std::uint32_t map,
                       const std::uint8_t local[32], std::uint8_t remote[32]);
// The same exchange. When *map is kLockstepAnyMap and the peer sent a map,
// *map becomes the peer's map. Two kLockstepAnyMap peers are a map mismatch.
int lockstep_handshake_map(int fd, std::uint32_t version, std::uint32_t *map,
                           const std::uint8_t local[32], std::uint8_t remote[32]);

// Exchange one frame of two active-low pads. Returns 0, or -1 on I/O.
int lockstep_exchange(int fd, std::uint16_t local_pad1, std::uint16_t local_pad2,
                      std::uint16_t *remote_pad1, std::uint16_t *remote_pad2);

void lockstep_close(int fd);

}  // namespace am3d::net
