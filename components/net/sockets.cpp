// SPDX-License-Identifier: GPL-3.0-or-later
#include "sockets.hpp"

#include <cerrno>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
using socklen_t = int;
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#endif

namespace am3d::net::sockets {
namespace {

#ifdef _WIN32
using Socket = SOCKET;
constexpr Socket kInvalid = INVALID_SOCKET;
#else
using Socket = int;
constexpr Socket kInvalid = -1;
#endif

bool connect_pending() {
#ifdef _WIN32
    return WSAGetLastError() == WSAEWOULDBLOCK;
#else
    return errno == EINPROGRESS;
#endif
}

}  // namespace

bool startup() {
#ifdef _WIN32
    static const bool ok = [] {
        WSADATA data;
        return WSAStartup(MAKEWORD(2, 2), &data) == 0;
    }();
    return ok;
#else
    return true;
#endif
}

void close_socket(int fd) {
    if (fd < 0) return;
#ifdef _WIN32
    closesocket(static_cast<Socket>(fd));
#else
    close(fd);
#endif
}

// A send to a peer that has gone must fail, not end this program with
// SIGPIPE: the other player's game may finish a frame sooner.
#if defined(MSG_NOSIGNAL)
constexpr int kSendFlags = MSG_NOSIGNAL;
#else
constexpr int kSendFlags = 0;
#endif

void no_sigpipe(int fd) {
#if defined(SO_NOSIGPIPE)
    const int on = 1;
    setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof on);
#else
    (void)fd;
#endif
}

int send_all(int fd, const void* data, std::size_t size) {
    const auto* bytes = static_cast<const char*>(data);
    std::size_t sent = 0;
    while (sent < size) {
        const int n = send(static_cast<Socket>(fd), bytes + sent, static_cast<int>(size - sent), kSendFlags);
        if (n <= 0) return -1;
        sent += static_cast<std::size_t>(n);
    }
    return 0;
}

int recv_all(int fd, void* data, std::size_t size) {
    auto* bytes = static_cast<char*>(data);
    std::size_t got = 0;
    while (got < size) {
        const int n = recv(static_cast<Socket>(fd), bytes + got, static_cast<int>(size - got), 0);
        if (n <= 0) return -1;
        got += static_cast<std::size_t>(n);
    }
    return 0;
}

int wait_ready(int fd, int timeout_ms, bool write) {
    fd_set set;
    FD_ZERO(&set);
    FD_SET(static_cast<Socket>(fd), &set);
    timeval wait{};
    wait.tv_sec = timeout_ms / 1000;
    wait.tv_usec = (timeout_ms % 1000) * 1000;
    const int n = select(fd + 1, write ? nullptr : &set, write ? &set : nullptr, nullptr, &wait);
    return n < 0 ? -1 : (n > 0 ? 1 : 0);
}

bool set_blocking(int fd, bool blocking) {
#ifdef _WIN32
    u_long mode = blocking ? 0 : 1;
    return ioctlsocket(static_cast<Socket>(fd), FIONBIO, &mode) == 0;
#else
    const int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) return false;
    return fcntl(fd, F_SETFL, blocking ? flags & ~O_NONBLOCK : flags | O_NONBLOCK) == 0;
#endif
}

void set_no_delay(int fd) {
    const int on = 1;
    setsockopt(static_cast<Socket>(fd), IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&on), sizeof on);
}

void set_receive_timeout(int fd, int timeout_ms) {
#ifdef _WIN32
    const DWORD wait = DWORD(timeout_ms);
#else
    timeval wait{};
    wait.tv_sec = timeout_ms / 1000;
    wait.tv_usec = (timeout_ms % 1000) * 1000;
#endif
    setsockopt(static_cast<Socket>(fd), SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&wait), sizeof wait);
}

int listen_on(const char* bind_host, std::uint16_t* port) {
    if (!startup() || !port) return -1;
    const Socket fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (fd == kInvalid) return -1;
#ifndef _WIN32
    // On Windows SO_REUSEADDR would let a second program take the same
    // port, so it is only set elsewhere, where it lets a port be reused
    // right after the last match.
    const int reuse = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&reuse), sizeof reuse);
#endif
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(*port);
    if (bind_host && bind_host[0] != '\0') {
        if (inet_pton(AF_INET, bind_host, &addr.sin_addr) != 1) {
            close_socket(static_cast<int>(fd));
            return -1;
        }
    } else {
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    }
    socklen_t length = sizeof addr;
    if (bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof addr) != 0 || listen(fd, 4) != 0 ||
        getsockname(fd, reinterpret_cast<sockaddr*>(&addr), &length) != 0) {
        close_socket(static_cast<int>(fd));
        return -1;
    }
    *port = ntohs(addr.sin_port);
    return static_cast<int>(fd);
}

int connect_to(const char* host, std::uint16_t port, int timeout_ms) {
    if (!startup() || !host) return -1;
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (inet_pton(AF_INET, host, &addr.sin_addr) != 1) return -1;
    const Socket raw = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (raw == kInvalid) return -1;
    const int fd = static_cast<int>(raw);
    if (!set_blocking(fd, false)) {
        close_socket(fd);
        return -1;
    }
    bool connected = connect(raw, reinterpret_cast<sockaddr*>(&addr), sizeof addr) == 0;
    if (!connected && connect_pending() && wait_ready(fd, timeout_ms, true) == 1) {
        int error = 0;
        socklen_t length = sizeof error;
        connected = getsockopt(raw, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&error), &length) == 0 &&
                    error == 0;
    }
    if (!connected || !set_blocking(fd, true)) {
        close_socket(fd);
        return -1;
    }
    set_no_delay(fd);
    no_sigpipe(fd);
    return fd;
}

int accept_from(int listen_fd) {
    if (listen_fd < 0) return -1;
    const Socket fd = accept(static_cast<Socket>(listen_fd), nullptr, nullptr);
    if (fd == kInvalid) return -1;
    set_no_delay(static_cast<int>(fd));
    no_sigpipe(static_cast<int>(fd));
    return static_cast<int>(fd);
}

}  // namespace am3d::net::sockets
