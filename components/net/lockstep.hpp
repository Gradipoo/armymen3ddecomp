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
// Version 7: full view tests objects against the full 240 lines.
constexpr std::uint32_t kLockstepFullViewVersion = 7u;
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
// remote_version, when given, gets the peer's version word.
int lockstep_handshake_map(int fd, std::uint32_t version, std::uint32_t *map,
                           const std::uint8_t local[32], std::uint8_t remote[32],
                           std::uint32_t *remote_version = nullptr);

// Exchange one frame of two active-low pads. Returns 0, or -1 on I/O.
int lockstep_exchange(int fd, std::uint16_t local_pad1, std::uint16_t local_pad2,
                      std::uint16_t *remote_pad1, std::uint16_t *remote_pad2);

void lockstep_close(int fd);

// Frames of input delay. With delay 0 each frame waits for the other
// computer's pad of that same frame, a full round trip, which is fine on
// one computer or a home network. Over the internet a round trip takes
// longer than a frame, so a pad read at frame N is applied at N + delay on
// both computers and the round trip happens while those frames run. Both
// peers must use the same delay: the handshake version carries it (see
// lockstep_version).
constexpr unsigned kLockstepMaxDelay = 8;
constexpr unsigned kLockstepInternetDelay = 4;
constexpr std::uint16_t kLockstepIdlePad = 0xffffu;
// A peer silent this long has gone.
constexpr int kLockstepTimeoutMs = 10000;

// The handshake version word: the protocol version in the low 16 bits, the
// game speed in percent in the next 8 (0 for 100), and the input delay in
// the top 8.
constexpr std::uint32_t lockstep_version(std::uint32_t protocol, unsigned delay, unsigned speed = 100) {
    return protocol | (speed == 100 ? 0u : std::uint32_t(speed & 0xffu) << 16) | (std::uint32_t(delay) << 24);
}
constexpr unsigned lockstep_version_delay(std::uint32_t version) { return version >> 24; }
constexpr unsigned lockstep_version_speed(std::uint32_t version) {
    return (version >> 16 & 0xffu) ? (version >> 16 & 0xffu) : 100u;
}
constexpr std::uint32_t lockstep_version_protocol(std::uint32_t version) { return version & 0xffffu; }

// One player's pad each frame over fd, with input delay. Holds the last
// delay + 1 pads it sent and nothing else, so it does not grow.
class LockstepPads {
public:
    LockstepPads(int fd, unsigned delay);
    // Sends this frame's local pad. Sets the pads to apply this frame: this
    // computer's and the other's. 0, or -1 when the peer is gone.
    int exchange(std::uint16_t local, std::uint16_t *applied_local, std::uint16_t *applied_remote);
    unsigned delay() const { return delay_; }

private:
    int fd_;
    unsigned delay_;
    std::uint64_t frame_ = 0;
    std::uint16_t sent_[kLockstepMaxDelay + 1];
};

}  // namespace am3d::net
