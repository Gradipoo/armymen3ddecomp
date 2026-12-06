// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::net {

// Bind 127.0.0.1 to an ephemeral port and listen. Returns a listen fd, or -1.
int lockstep_listen(std::uint16_t *port);
int lockstep_accept(int listen_fd);
int lockstep_connect(const char *host, std::uint16_t port);

// Exchange 32-byte hashes. Returns 0 when they match, 1 when they differ, -1 on I/O.
int lockstep_handshake(int fd, const std::uint8_t local[32], std::uint8_t remote[32]);

// Exchange one frame of two active-low pads. Returns 0, or -1 on I/O.
int lockstep_exchange(int fd, std::uint16_t local_pad1, std::uint16_t local_pad2,
                      std::uint16_t *remote_pad1, std::uint16_t *remote_pad2);

void lockstep_close(int fd);

}  // namespace am3d::net
