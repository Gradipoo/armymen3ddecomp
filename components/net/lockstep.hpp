// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::net {

constexpr std::uint32_t kLockstepVersion = 1u;

// Bind bind_host (default 127.0.0.1) and listen. port 0 picks ephemeral.
// Returns a listen fd, or -1.
int lockstep_listen(std::uint16_t *port, const char *bind_host = nullptr);
int lockstep_accept(int listen_fd);
int lockstep_connect(const char *host, std::uint16_t port);

// Exchange version, map index, and a 32-byte hash.
// Returns 0 when they match, 1 hash mismatch, 2 version mismatch,
// 3 map mismatch, or -1 on I/O.
int lockstep_handshake(int fd, std::uint32_t version, std::uint32_t map,
                       const std::uint8_t local[32], std::uint8_t remote[32]);

// Exchange one frame of two active-low pads. Returns 0, or -1 on I/O.
int lockstep_exchange(int fd, std::uint16_t local_pad1, std::uint16_t local_pad2,
                      std::uint16_t *remote_pad1, std::uint16_t *remote_pad2);

void lockstep_close(int fd);

}  // namespace am3d::net
