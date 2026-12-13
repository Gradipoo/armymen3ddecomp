// SPDX-License-Identifier: GPL-3.0-or-later
// Socket helpers shared by the lockstep link and the relay. IPv4 TCP.
#pragma once

#include <cstddef>
#include <cstdint>

namespace am3d::net::sockets {

// WSAStartup once on Windows. Always true elsewhere.
bool startup();
void close_socket(int fd);
// Sends or receives every byte. 0, or -1 on error or a closed peer. A send
// to a closed peer fails instead of raising SIGPIPE.
int send_all(int fd, const void* data, std::size_t size);
int recv_all(int fd, void* data, std::size_t size);
// 1 when fd is ready to read (or write), 0 on timeout, -1 on error.
int wait_ready(int fd, int timeout_ms, bool write);
bool set_blocking(int fd, bool blocking);
// Sends each small lockstep message at once instead of waiting to batch it.
void set_no_delay(int fd);
// A receive that waits longer than timeout_ms fails, so a vanished peer
// ends the match instead of freezing it.
void set_receive_timeout(int fd, int timeout_ms);
// A listening socket on bind_host (an IPv4 address, nullptr for 127.0.0.1)
// and *port (0 picks a free one; *port gets the port bound). -1 on error.
int listen_on(const char* bind_host, std::uint16_t* port);
// connect with a timeout. The socket, or -1.
int connect_to(const char* host, std::uint16_t port, int timeout_ms);
// accept. The socket, or -1.
int accept_from(int listen_fd);
// Stops a send on fd raising SIGPIPE where the system needs it per socket.
// connect_to and accept_from already do this.
void no_sigpipe(int fd);

}  // namespace am3d::net::sockets
