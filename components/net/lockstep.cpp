// SPDX-License-Identifier: GPL-3.0-or-later
#include "lockstep.hpp"

#include <cerrno>
#include <cstddef>
#include <cstring>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
using socklen_t = int;
#define CLOSESOCK closesocket
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <fcntl.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#define SOCKET int
#define INVALID_SOCKET -1
#define CLOSESOCK close
#endif

namespace am3d::net {
namespace {

#ifdef _WIN32
bool startup() {
    static bool ready = false;
    static bool ok = false;
    if (!ready) {
        WSADATA data;
        ok = WSAStartup(MAKEWORD(2, 2), &data) == 0;
        ready = true;
    }
    return ok;
}
#else
bool startup() {
    return true;
}
#endif

int send_all(int fd, const void *data, size_t size) {
    const auto *bytes = static_cast<const std::uint8_t *>(data);
    size_t sent = 0;
    while (sent < size) {
        const int n = send(fd, reinterpret_cast<const char *>(bytes + sent),
                           static_cast<int>(size - sent), 0);
        if (n <= 0) return -1;
        sent += static_cast<size_t>(n);
    }
    return 0;
}

int recv_all(int fd, void *data, size_t size) {
    auto *bytes = static_cast<std::uint8_t *>(data);
    size_t got = 0;
    while (got < size) {
        const int n = recv(fd, reinterpret_cast<char *>(bytes + got),
                           static_cast<int>(size - got), 0);
        if (n <= 0) return -1;
        got += static_cast<size_t>(n);
    }
    return 0;
}

}  // namespace

int lockstep_listen(std::uint16_t *port, const char *bind_host) {
    if (!startup() || !port) return -1;
    const SOCKET fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (fd == INVALID_SOCKET) return -1;
    const int reuse = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char *>(&reuse),
               sizeof reuse);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(*port != 0 ? *port : 0);
    if (bind_host != nullptr && bind_host[0] != '\0') {
        if (inet_pton(AF_INET, bind_host, &addr.sin_addr) != 1) {
            CLOSESOCK(fd);
            return -1;
        }
    } else {
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    }
    if (bind(fd, reinterpret_cast<sockaddr *>(&addr), sizeof addr) != 0 ||
        listen(fd, 1) != 0) {
        CLOSESOCK(fd);
        return -1;
    }
    socklen_t len = sizeof addr;
    if (getsockname(fd, reinterpret_cast<sockaddr *>(&addr), &len) != 0) {
        CLOSESOCK(fd);
        return -1;
    }
    *port = ntohs(addr.sin_port);
    return static_cast<int>(fd);
}

int lockstep_accept(int listen_fd) {
    if (listen_fd < 0) return -1;
    const SOCKET fd = accept(listen_fd, nullptr, nullptr);
    if (fd == INVALID_SOCKET) return -1;
    return static_cast<int>(fd);
}

int lockstep_connect(const char *host, std::uint16_t port) {
    if (!startup() || !host) return -1;
    const SOCKET fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (fd == INVALID_SOCKET) return -1;
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (inet_pton(AF_INET, host, &addr.sin_addr) != 1 ||
        connect(fd, reinterpret_cast<sockaddr *>(&addr), sizeof addr) != 0) {
        CLOSESOCK(fd);
        return -1;
    }
    return static_cast<int>(fd);
}

namespace {

// 1 when fd is ready to read (or write), 0 on timeout, -1 on error.
int wait_ready(SOCKET fd, int timeout_ms, bool write) {
    fd_set set;
    FD_ZERO(&set);
    FD_SET(fd, &set);
    timeval wait{};
    wait.tv_sec = timeout_ms / 1000;
    wait.tv_usec = (timeout_ms % 1000) * 1000;
    const int n = select(static_cast<int>(fd) + 1, write ? nullptr : &set, write ? &set : nullptr,
                         nullptr, &wait);
    return n < 0 ? -1 : (n > 0 ? 1 : 0);
}

bool set_blocking(SOCKET fd, bool blocking) {
#ifdef _WIN32
    u_long mode = blocking ? 0 : 1;
    return ioctlsocket(fd, FIONBIO, &mode) == 0;
#else
    const int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) return false;
    return fcntl(fd, F_SETFL, blocking ? flags & ~O_NONBLOCK : flags | O_NONBLOCK) == 0;
#endif
}

bool connect_pending() {
#ifdef _WIN32
    return WSAGetLastError() == WSAEWOULDBLOCK;
#else
    return errno == EINPROGRESS;
#endif
}

}  // namespace

int lockstep_accept_wait(int listen_fd, int timeout_ms) {
    if (listen_fd < 0) return -1;
    const int ready = wait_ready(static_cast<SOCKET>(listen_fd), timeout_ms, false);
    if (ready <= 0) return ready == 0 ? -2 : -1;
    return lockstep_accept(listen_fd);
}

int lockstep_connect_wait(const char *host, std::uint16_t port, int timeout_ms) {
    if (!startup() || !host) return -1;
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (inet_pton(AF_INET, host, &addr.sin_addr) != 1) return -1;
    const SOCKET fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (fd == INVALID_SOCKET) return -1;
    if (!set_blocking(fd, false)) {
        CLOSESOCK(fd);
        return -1;
    }
    bool connected = connect(fd, reinterpret_cast<sockaddr *>(&addr), sizeof addr) == 0;
    if (!connected && connect_pending() && wait_ready(fd, timeout_ms, true) == 1) {
        int error = 0;
        socklen_t length = sizeof error;
        connected = getsockopt(fd, SOL_SOCKET, SO_ERROR, reinterpret_cast<char *>(&error), &length) == 0 &&
                    error == 0;
    }
    if (!connected || !set_blocking(fd, true)) {
        CLOSESOCK(fd);
        return -1;
    }
    return static_cast<int>(fd);
}

int lockstep_handshake(int fd, std::uint32_t version, std::uint32_t map,
                       const std::uint8_t local[32], std::uint8_t remote[32]) {
    return lockstep_handshake_map(fd, version, &map, local, remote);
}

int lockstep_handshake_map(int fd, std::uint32_t version, std::uint32_t *map_inout,
                           const std::uint8_t local[32], std::uint8_t remote[32]) {
    if (fd < 0 || !map_inout || !local || !remote) return -1;
    const std::uint32_t map = *map_inout;
    std::uint8_t local_msg[40];
    local_msg[0] = static_cast<std::uint8_t>(version);
    local_msg[1] = static_cast<std::uint8_t>(version >> 8);
    local_msg[2] = static_cast<std::uint8_t>(version >> 16);
    local_msg[3] = static_cast<std::uint8_t>(version >> 24);
    local_msg[4] = static_cast<std::uint8_t>(map);
    local_msg[5] = static_cast<std::uint8_t>(map >> 8);
    local_msg[6] = static_cast<std::uint8_t>(map >> 16);
    local_msg[7] = static_cast<std::uint8_t>(map >> 24);
    std::memcpy(local_msg + 8, local, 32);
    std::uint8_t remote_msg[40];
    if (send_all(fd, local_msg, sizeof local_msg) != 0 ||
        recv_all(fd, remote_msg, sizeof remote_msg) != 0) {
        return -1;
    }
    const std::uint32_t remote_version = static_cast<std::uint32_t>(remote_msg[0]) |
                                         (static_cast<std::uint32_t>(remote_msg[1]) << 8) |
                                         (static_cast<std::uint32_t>(remote_msg[2]) << 16) |
                                         (static_cast<std::uint32_t>(remote_msg[3]) << 24);
    const std::uint32_t remote_map = static_cast<std::uint32_t>(remote_msg[4]) |
                                     (static_cast<std::uint32_t>(remote_msg[5]) << 8) |
                                     (static_cast<std::uint32_t>(remote_msg[6]) << 16) |
                                     (static_cast<std::uint32_t>(remote_msg[7]) << 24);
    std::memcpy(remote, remote_msg + 8, 32);
    if (remote_version != version) return 2;
    const bool takes = map == kLockstepAnyMap;
    const bool gives = remote_map == kLockstepAnyMap;
    if (takes && gives) return 3;
    if (takes) *map_inout = remote_map;
    else if (!gives && remote_map != map) return 3;
    return std::memcmp(local, remote, 32) == 0 ? 0 : 1;
}

int lockstep_exchange(int fd, std::uint16_t local_pad1, std::uint16_t local_pad2,
                      std::uint16_t *remote_pad1, std::uint16_t *remote_pad2) {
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

void lockstep_close(int fd) {
    if (fd >= 0) CLOSESOCK(fd);
}

}  // namespace am3d::net
