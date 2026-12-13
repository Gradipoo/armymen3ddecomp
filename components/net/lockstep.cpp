// SPDX-License-Identifier: GPL-3.0-or-later
#include "lockstep.hpp"

#include "sockets.hpp"

#include <cstring>

namespace am3d::net {

using namespace sockets;

int lockstep_listen(std::uint16_t* port, const char* bind_host) {
    return listen_on(bind_host, port);
}

int lockstep_accept(int listen_fd) {
    return accept_from(listen_fd);
}

int lockstep_connect(const char* host, std::uint16_t port) {
    return connect_to(host, port, 5000);
}

int lockstep_accept_wait(int listen_fd, int timeout_ms) {
    if (listen_fd < 0) return -1;
    const int ready = wait_ready(listen_fd, timeout_ms, false);
    if (ready <= 0) return ready == 0 ? -2 : -1;
    return accept_from(listen_fd);
}

int lockstep_connect_wait(const char* host, std::uint16_t port, int timeout_ms) {
    return connect_to(host, port, timeout_ms);
}

int lockstep_handshake(int fd, std::uint32_t version, std::uint32_t map,
                       const std::uint8_t local[32], std::uint8_t remote[32]) {
    return lockstep_handshake_map(fd, version, &map, local, remote);
}

namespace {

void put_word(std::uint8_t* out, std::uint32_t word) {
    for (int i = 0; i < 4; ++i) out[i] = static_cast<std::uint8_t>(word >> (8 * i));
}

std::uint32_t get_word(const std::uint8_t* in) {
    return std::uint32_t(in[0]) | std::uint32_t(in[1]) << 8 | std::uint32_t(in[2]) << 16 |
           std::uint32_t(in[3]) << 24;
}

}  // namespace

int lockstep_handshake_map(int fd, std::uint32_t version, std::uint32_t* map_inout,
                           const std::uint8_t local[32], std::uint8_t remote[32],
                           std::uint32_t* remote_version_out) {
    if (fd < 0 || !map_inout || !local || !remote) return -1;
    const std::uint32_t map = *map_inout;
    std::uint8_t local_msg[40];
    put_word(local_msg, version);
    put_word(local_msg + 4, map);
    std::memcpy(local_msg + 8, local, 32);
    std::uint8_t remote_msg[40];
    if (send_all(fd, local_msg, sizeof local_msg) != 0 || recv_all(fd, remote_msg, sizeof remote_msg) != 0)
        return -1;
    const std::uint32_t remote_version = get_word(remote_msg);
    const std::uint32_t remote_map = get_word(remote_msg + 4);
    std::memcpy(remote, remote_msg + 8, 32);
    if (remote_version_out) *remote_version_out = remote_version;
    if (remote_version != version) return 2;
    const bool takes = map == kLockstepAnyMap;
    const bool gives = remote_map == kLockstepAnyMap;
    if (takes && gives) return 3;
    if (takes) *map_inout = remote_map;
    else if (!gives && remote_map != map) return 3;
    return std::memcmp(local, remote, 32) == 0 ? 0 : 1;
}

int lockstep_exchange(int fd, std::uint16_t local_pad1, std::uint16_t local_pad2,
                      std::uint16_t* remote_pad1, std::uint16_t* remote_pad2) {
    if (fd < 0 || !remote_pad1 || !remote_pad2) return -1;
    const std::uint8_t local[4] = {
        static_cast<std::uint8_t>(local_pad1),
        static_cast<std::uint8_t>(local_pad1 >> 8),
        static_cast<std::uint8_t>(local_pad2),
        static_cast<std::uint8_t>(local_pad2 >> 8),
    };
    std::uint8_t remote[4];
    if (send_all(fd, local, 4) != 0 || recv_all(fd, remote, 4) != 0) return -1;
    *remote_pad1 = static_cast<std::uint16_t>(remote[0] | (std::uint16_t(remote[1]) << 8));
    *remote_pad2 = static_cast<std::uint16_t>(remote[2] | (std::uint16_t(remote[3]) << 8));
    return 0;
}

LockstepPads::LockstepPads(int fd, unsigned delay)
    : fd_(fd), delay_(delay < kLockstepMaxDelay ? delay : kLockstepMaxDelay) {
    for (auto& pad : sent_) pad = kLockstepIdlePad;
    if (fd_ >= 0) set_receive_timeout(fd_, kLockstepTimeoutMs);
}

int LockstepPads::exchange(std::uint16_t local, std::uint16_t* applied_local, std::uint16_t* applied_remote) {
    if (fd_ < 0 || !applied_local || !applied_remote) return -1;
    // The pad read now is sent now and applied delay frames later, on both
    // computers. Until then the first frames apply no buttons.
    const unsigned slots = delay_ + 1;
    sent_[frame_ % slots] = local;
    const std::uint8_t message[4] = {static_cast<std::uint8_t>(local), static_cast<std::uint8_t>(local >> 8),
                                     0xff, 0xff};
    // The other game may already have played its last frame and closed. Its
    // pads for the frames still to play are waiting to be read, so a failed
    // send only ends the match when nothing more can be read.
    const bool sent = send_all(fd_, message, sizeof message) == 0;
    if (!sent && delay_ == 0) return -1;
    if (frame_ < delay_) {
        *applied_local = kLockstepIdlePad;
        *applied_remote = kLockstepIdlePad;
    } else {
        std::uint8_t remote[4];
        if (recv_all(fd_, remote, sizeof remote) != 0) return -1;
        *applied_local = sent_[(frame_ - delay_) % slots];
        *applied_remote = static_cast<std::uint16_t>(remote[0] | (std::uint16_t(remote[1]) << 8));
    }
    ++frame_;
    return 0;
}

void lockstep_close(int fd) {
    close_socket(fd);
}

}  // namespace am3d::net
