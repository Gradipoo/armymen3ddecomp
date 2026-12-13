// SPDX-License-Identifier: GPL-3.0-or-later
#include "relay.hpp"

#include "sockets.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cstring>
#include <random>
#include <vector>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <sys/select.h>
#include <sys/socket.h>
#endif

namespace am3d::net {

using namespace sockets;

namespace {

constexpr char kMagic[4] = {'A', 'M', '3', 'R'};
constexpr std::uint8_t kProtocol = 1;
constexpr std::size_t kTokenField = 16;
// A connection gets this long to send its hello.
constexpr int kHelloWaitMs = 3000;
constexpr std::size_t kMostPending = 8;

bool parse_ipv4(const std::string& text, std::uint32_t* out) {
    in_addr addr{};
    if (inet_pton(AF_INET, text.c_str(), &addr) != 1) return false;
    *out = ntohl(addr.s_addr);
    return true;
}

std::string trim(std::string_view text) {
    std::size_t begin = 0, end = text.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(text[begin]))) ++begin;
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1]))) --end;
    return std::string(text.substr(begin, end - begin));
}

std::string upper(std::string text) {
    for (char& c : text) c = char(std::toupper(static_cast<unsigned char>(c)));
    return text;
}

bool token_ok(const std::string& token) {
    return token.size() == kTokenLength &&
           std::all_of(token.begin(), token.end(), [](char c) { return kTokenLetters.find(c) != std::string_view::npos; });
}

std::array<std::uint8_t, kRelayHelloSize> hello(RelayRole role, const std::string& token, const std::string& build) {
    std::array<std::uint8_t, kRelayHelloSize> out{};
    std::memcpy(out.data(), kMagic, 4);
    out[4] = kProtocol;
    out[5] = static_cast<std::uint8_t>(role);
    std::memcpy(out.data() + 8, token.data(), (std::min)(token.size(), kTokenField));
    std::memcpy(out.data() + 8 + kTokenField, build.data(), (std::min)(build.size(), kRelayBuildSize));
    return out;
}

std::string field(const std::uint8_t* bytes, std::size_t size) {
    std::size_t length = 0;
    while (length < size && bytes[length] != 0) ++length;
    return std::string(reinterpret_cast<const char*>(bytes), length);
}

}  // namespace

std::string format_link(const RelayLink& link) {
    return "am3d:" + link.host + ":" + std::to_string(link.port) + ":" + link.token;
}

std::optional<RelayLink> parse_link(std::string_view text) {
    const std::string line = trim(text);
    if (line.size() < 5 || upper(line.substr(0, 5)) != "AM3D:") return std::nullopt;
    const std::string rest = line.substr(5);
    const auto first = rest.find(':');
    const auto second = first == std::string::npos ? first : rest.find(':', first + 1);
    if (second == std::string::npos || rest.find(':', second + 1) != std::string::npos) return std::nullopt;
    RelayLink link;
    link.host = rest.substr(0, first);
    const std::string port = rest.substr(first + 1, second - first - 1);
    link.token = upper(rest.substr(second + 1));
    std::uint32_t address = 0;
    if (!parse_ipv4(link.host, &address) || port.empty() || port.size() > 5 ||
        !std::all_of(port.begin(), port.end(), [](char c) { return c >= '0' && c <= '9'; }))
        return std::nullopt;
    const unsigned long number = std::stoul(port);
    if (number == 0 || number > 65535 || !token_ok(link.token)) return std::nullopt;
    link.port = static_cast<std::uint16_t>(number);
    return link;
}

std::string make_token() {
    std::random_device device;
    // The clock is mixed in too, in case a platform's random_device is weak.
    std::seed_seq seed{device(), device(), device(),
                       unsigned(std::chrono::high_resolution_clock::now().time_since_epoch().count())};
    std::mt19937 random(seed);
    std::uniform_int_distribution<std::size_t> pick(0, kTokenLetters.size() - 1);
    std::string token;
    for (std::size_t i = 0; i < kTokenLength; ++i) token += kTokenLetters[pick(random)];
    return token;
}

bool private_ipv4(const std::string& text) {
    std::uint32_t a = 0;
    if (!parse_ipv4(text, &a)) return true;
    const auto in = [a](std::uint32_t base, int bits) { return (a >> (32 - bits)) == (base >> (32 - bits)); };
    return in(0x00000000u, 8) || in(0x0a000000u, 8) || in(0x64400000u, 10) || in(0x7f000000u, 8) ||
           in(0xa9fe0000u, 16) || in(0xac100000u, 12) || in(0xc0a80000u, 16);
}

int relay_connect(const RelayLink& link, RelayRole role, const std::string& build, int timeout_ms,
                  char* reply, std::string* other_build) {
    if (reply) *reply = 0;
    const int fd = connect_to(link.host.c_str(), link.port, timeout_ms);
    if (fd < 0) return -1;
    const auto message = hello(role, link.token, build);
    char answer = 0;
    if (send_all(fd, message.data(), message.size()) != 0 || wait_ready(fd, timeout_ms, false) != 1 ||
        recv_all(fd, &answer, 1) != 0) {
        close_socket(fd);
        return -1;
    }
    if (reply) *reply = answer;
    if (answer == kRelayWaiting) return fd;
    std::uint8_t name[kRelayBuildSize];
    if (answer == kRelayOtherBuild && other_build && wait_ready(fd, timeout_ms, false) == 1 &&
        recv_all(fd, name, sizeof name) == 0)
        *other_build = field(name, sizeof name);
    close_socket(fd);
    return -1;
}

int relay_wait_paired(int fd, int timeout_ms) {
    const int ready = wait_ready(fd, timeout_ms, false);
    if (ready == 0) return 0;
    char answer = 0;
    if (ready < 0 || recv_all(fd, &answer, 1) != 0) return -1;
    return answer == kRelayPaired ? 1 : -1;
}

namespace {

struct Pending {
    int fd;
    std::chrono::steady_clock::time_point deadline;
};

struct Seat {
    int fd = -1;
    std::string build;
};

void refuse(int fd, char why) {
    send_all(fd, &why, 1);
    close_socket(fd);
}

// Reads a waiting connection's hello and gives it its seat, or turns it away.
void take_seat(int fd, const std::string& token, Seat& host, Seat& join) {
    std::uint8_t message[kRelayHelloSize];
    if (recv_all(fd, message, sizeof message) != 0 || std::memcmp(message, kMagic, 4) != 0 ||
        message[4] != kProtocol || message[5] > 1) {
        close_socket(fd);
        return;
    }
    if (field(message + 8, kTokenField) != token) {
        refuse(fd, kRelayBadToken);
        return;
    }
    Seat& place = message[5] == 0 ? host : join;
    if (place.fd >= 0) {
        refuse(fd, kRelayBusy);
        return;
    }
    const std::string build = field(message + 8 + kTokenField, kRelayBuildSize);
    // A joiner on another build is told the host's and turned away. The host
    // keeps waiting for someone on the same build.
    const Seat& other = &place == &host ? join : host;
    if (other.fd >= 0 && other.build != build) {
        const int joiner = &place == &join ? fd : other.fd;
        const std::string host_build = &place == &host ? build : other.build;
        std::uint8_t reply[1 + kRelayBuildSize]{};
        reply[0] = std::uint8_t(kRelayOtherBuild);
        std::memcpy(reply + 1, host_build.data(), (std::min)(host_build.size(), kRelayBuildSize));
        send_all(joiner, reply, sizeof reply);
        close_socket(joiner);
        if (joiner == other.fd) join = Seat{};
        if (joiner == fd) return;
    }
    const char waiting = kRelayWaiting;
    if (send_all(fd, &waiting, 1) != 0) {
        close_socket(fd);
        return;
    }
    place.fd = fd;
    place.build = build;
}

// Passes bytes between a and b until one closes. 0 when one side closed,
// -1 on error or stop.
int pass_through(int a, int b, const std::atomic<bool>* stop) {
    char buffer[4096];
    for (;;) {
        if (stop && stop->load()) return -1;
        fd_set set;
        FD_ZERO(&set);
        FD_SET(a, &set);
        FD_SET(b, &set);
        timeval wait{0, 200000};
        const int n = select((std::max)(a, b) + 1, &set, nullptr, nullptr, &wait);
        if (n < 0) return -1;
        for (const auto [from, to] : {std::pair{a, b}, std::pair{b, a}}) {
            if (!FD_ISSET(from, &set)) continue;
            const int got = recv(from, buffer, sizeof buffer, 0);
            if (got <= 0) return 0;
            if (send_all(to, buffer, std::size_t(got)) != 0) return 0;
        }
    }
}

}  // namespace

int run_relay(int listen_fd, const std::string& token, int host_wait_ms, const std::atomic<bool>* stop) {
    using clock = std::chrono::steady_clock;
    const auto host_deadline = clock::now() + std::chrono::milliseconds(host_wait_ms);
    std::vector<Pending> pending;
    Seat host, join;
    const auto finish = [&](int result) {
        for (const auto& p : pending) close_socket(p.fd);
        close_socket(host.fd);
        close_socket(join.fd);
        return result;
    };
    while (host.fd < 0 || join.fd < 0) {
        if (stop && stop->load()) return finish(1);
        const auto now = clock::now();
        if (host.fd < 0 && now > host_deadline) return finish(1);
        fd_set set;
        FD_ZERO(&set);
        int top = listen_fd;
        FD_SET(listen_fd, &set);
        for (const auto& p : pending) {
            FD_SET(p.fd, &set);
            top = (std::max)(top, p.fd);
        }
        // A seated player who leaves frees the seat; the host leaving ends it.
        for (const int fd : {host.fd, join.fd})
            if (fd >= 0) {
                FD_SET(fd, &set);
                top = (std::max)(top, fd);
            }
        timeval wait{0, 200000};
        if (select(top + 1, &set, nullptr, nullptr, &wait) < 0) return finish(-1);
        if (host.fd >= 0 && FD_ISSET(host.fd, &set)) return finish(1);
        if (join.fd >= 0 && FD_ISSET(join.fd, &set)) {
            close_socket(join.fd);
            join = Seat{};
        }
        for (std::size_t i = 0; i < pending.size();) {
            if (FD_ISSET(pending[i].fd, &set)) {
                take_seat(pending[i].fd, token, host, join);
            } else if (now <= pending[i].deadline) {
                ++i;
                continue;
            } else {
                close_socket(pending[i].fd);
            }
            pending.erase(pending.begin() + std::ptrdiff_t(i));
        }
        if (FD_ISSET(listen_fd, &set)) {
            const int fd = accept_from(listen_fd);
            if (fd >= 0) {
                if (pending.size() >= kMostPending) close_socket(fd);
                else pending.push_back({fd, clock::now() + std::chrono::milliseconds(kHelloWaitMs)});
            }
        }
    }
    for (const auto& p : pending) close_socket(p.fd);
    pending.clear();
    const char paired = kRelayPaired;
    if (send_all(host.fd, &paired, 1) != 0 || send_all(join.fd, &paired, 1) != 0) return finish(1);
    const int result = pass_through(host.fd, join.fd, stop);
    return finish(result == 0 ? 0 : -1);
}

}  // namespace am3d::net
