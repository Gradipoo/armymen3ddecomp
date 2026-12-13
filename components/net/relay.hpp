// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <atomic>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace am3d::net {

// Internet play goes through a relay on the host's computer
// (src/relay/main.cpp). The host's game and the joining player both connect
// to it and send a hello with the session token from the join link. Once
// both are there it passes their bytes through, and the lockstep handshake
// and frames run over that as over a direct connection.
//
// A join link is am3d:<IPv4>:<port>:<token>.
struct RelayLink {
    std::string host;
    std::uint16_t port = 0;
    std::string token;
};

std::string format_link(const RelayLink& link);
// Reads a link with any case and surrounding spaces or line breaks.
std::optional<RelayLink> parse_link(std::string_view text);

// The token letters: no I, O, 0 or 1, so a link read aloud stays right.
constexpr std::string_view kTokenLetters = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
constexpr std::size_t kTokenLength = 12;
std::string make_token();

// True for addresses no one outside the network can reach: 0/8, 10/8,
// 100.64/10 (carrier NAT), 127/8, 169.254/16, 172.16/12 and 192.168/16.
bool private_ipv4(const std::string& address);

enum class RelayRole : std::uint8_t { host = 0, join = 1 };

// The hello is 56 bytes: "AM3R", protocol version 1, the role, two zero
// bytes, the 12-letter token padded with zeros to 16 bytes, and the build
// name padded with zeros to 32 bytes.
constexpr std::size_t kRelayHelloSize = 56;
constexpr std::size_t kRelayBuildSize = 32;

// One byte the relay sends back.
enum RelayReply : char {
    kRelayWaiting = 'W',    // accepted, waiting for the other player
    kRelayPaired = 'P',     // both are here; bytes now pass through
    kRelayBadToken = 'T',   // wrong token, closed
    kRelayBusy = 'B',       // that seat is taken, closed
    kRelayOtherBuild = 'V'  // the other player runs another build, then 32 bytes of its name, closed
};

// Connects to the relay and sends the hello. Returns the socket after a
// kRelayWaiting reply. Otherwise -1, with *reply set to the relay's answer
// or 0 when nothing answered, and *other_build to the host's build after
// kRelayOtherBuild.
int relay_connect(const RelayLink& link, RelayRole role, const std::string& build, int timeout_ms,
                  char* reply, std::string* other_build = nullptr);

// 1 once kRelayPaired arrived, 0 while still waiting after timeout_ms,
// -1 when the relay closed or sent something else.
int relay_wait_paired(int fd, int timeout_ms);

// The relay itself. Accepts on listen_fd until one host and one joiner with
// the right token are there, then passes bytes both ways until either one
// leaves. Returns 0 after a match, 1 when the host left or never came
// within host_wait_ms, -1 on a socket error. stop, when given, is read
// between waits and ends the relay early.
int run_relay(int listen_fd, const std::string& token, int host_wait_ms,
              const std::atomic<bool>* stop = nullptr);

}  // namespace am3d::net
