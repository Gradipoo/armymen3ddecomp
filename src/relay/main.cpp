// SPDX-License-Identifier: GPL-3.0-or-later
// am3d_relay: the host's side of an internet match. Host game starts it.
//
//   am3d_relay --status FILE [--port 47391]
//
// It listens for TCP on every network of this computer, asks the router to
// forward the port (UPnP, then NAT-PMP, then PCP), and writes the join link
// to FILE (components/net/relay_process.hpp). The host's game and the joining
// player then both connect with the link's token, and the relay passes their
// bytes through until either leaves. It removes the router port as it ends.
//
// For tests: --address A puts A in the link and skips the router, --token T
// fixes the token, --no-map skips the router, --gateway G, --pmp-port N and
// --ssdp A:N point the router requests elsewhere, --map-wait MS shortens
// them, --host-wait MS is how long it waits for the host's game.

#include "firewall.hpp"
#include "portmap.hpp"
#include "relay.hpp"
#include "relay_process.hpp"
#include "sockets.hpp"

#include <atomic>
#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace {

std::atomic<bool> stop_requested{false};

void on_signal(int) { stop_requested.store(true); }

#ifdef _WIN32
BOOL WINAPI on_console(DWORD) {
    stop_requested.store(true);
    return TRUE;
}
#endif

std::filesystem::path own_path(const char* argv0) {
#ifdef _WIN32
    wchar_t path[MAX_PATH * 4];
    const DWORD length = GetModuleFileNameW(nullptr, path, DWORD(std::size(path)));
    if (length > 0 && length < std::size(path)) return std::filesystem::path(path);
#endif
    std::error_code error;
    const auto absolute = std::filesystem::absolute(argv0, error);
    return error ? std::filesystem::path(argv0) : absolute;
}

bool number(const std::string& text, unsigned long most, unsigned long* out) {
    if (text.empty() || text.size() > 9 || text.find_first_not_of("0123456789") != std::string::npos) return false;
    *out = std::stoul(text);
    return *out <= most;
}

int usage() {
    std::cerr << "usage: am3d_relay --status FILE [--port N] [--address A] [--token T] [--no-map]\n"
                 "       [--gateway G] [--pmp-port N] [--ssdp A:N] [--map-wait MS] [--host-wait MS]\n";
    return 2;
}

}  // namespace

int main(int argc, char** argv) {
    namespace net = am3d::net;
    namespace relay = am3d::relay;
    std::filesystem::path status_path;
    std::uint16_t port = 47391;
    std::string address, token;
    bool map = true;
    int host_wait = 60000;
    relay::PortmapOptions options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const bool has_value = i + 1 < argc;
        unsigned long value = 0;
        if (arg == "--status" && has_value) status_path = argv[++i];
        else if (arg == "--port" && has_value && number(argv[++i], 65535, &value)) port = std::uint16_t(value);
        else if (arg == "--address" && has_value) address = argv[++i];
        else if (arg == "--token" && has_value) token = argv[++i];
        else if (arg == "--no-map") map = false;
        else if (arg == "--gateway" && has_value) options.gateway = argv[++i];
        else if (arg == "--pmp-port" && has_value && number(argv[++i], 65535, &value)) options.pmp_port = std::uint16_t(value);
        else if (arg == "--ssdp" && has_value) {
            const std::string target = argv[++i];
            const auto colon = target.rfind(':');
            if (colon == std::string::npos || !number(target.substr(colon + 1), 65535, &value)) return usage();
            options.ssdp_address = target.substr(0, colon);
            options.ssdp_port = std::uint16_t(value);
        } else if (arg == "--map-wait" && has_value && number(argv[++i], 60000, &value)) options.wait_ms = int(value);
        else if (arg == "--host-wait" && has_value && number(argv[++i], 3600000, &value)) host_wait = int(value);
        else return usage();
    }
    if (status_path.empty()) return usage();
    std::signal(SIGINT, on_signal);
    std::signal(SIGTERM, on_signal);
#ifdef SIGPIPE
    // A player who leaves must not end the relay before it removes the port.
    std::signal(SIGPIPE, SIG_IGN);
#endif
#ifdef _WIN32
    SetConsoleCtrlHandler(on_console, TRUE);
    net::watch_for_stop(&stop_requested);
#endif

    net::RelayStatus status;
    const auto fail = [&](const std::string& why) {
        status.error = why;
        net::write_relay_status(status_path, status);
        std::cerr << "relay: " << why << '\n';
        return 1;
    };
    if (!net::sockets::startup()) return fail("NO NETWORK");

    // Only another computer needs the firewall rule. The tests' loopback
    // relay skips it, so it never asks.
    if (address != "127.0.0.1")
        if (const std::string line = relay::ensure_firewall_rule(own_path(argv[0])); !line.empty())
            std::cerr << "relay: " << line << '\n';

    // The first free port from the one asked for.
    int listen_fd = -1;
    std::uint16_t bound = 0;
    // Port 0 lets the system pick one.
    for (std::uint16_t tries = 0; tries < (port ? 10 : 1) && listen_fd < 0; ++tries) {
        bound = std::uint16_t(port + tries);
        listen_fd = net::sockets::listen_on("0.0.0.0", &bound);
    }
    if (listen_fd < 0) return fail("NO FREE PORT FOR THE RELAY");

    if (token.empty()) token = net::make_token();
    relay::Mapping mapping;
    net::RelayLink link{address, bound, token};
    if (address.empty()) {
        const std::string gateway = options.gateway.empty() ? relay::default_gateway() : options.gateway;
        options.gateway = gateway;
        const std::string local = relay::local_address(gateway.empty() ? "1.1.1.1" : gateway);
        if (local.empty()) {
            net::sockets::close_socket(listen_fd);
            return fail("THIS COMPUTER IS NOT ON A NETWORK");
        }
        link.host = local;
        status.lan_only = true;
        // Many routers do not loop their own public address back inside,
        // so a player on the host's network joins by this one.
        status.home_link = net::format_link(net::RelayLink{local, bound, token});
        if (map) {
            mapping = relay::map_port(bound, local, options);
            if (!mapping.ok) {
                status.note = "YOUR ROUTER DID NOT OPEN A PORT. ONLY YOUR NETWORK CAN JOIN.";
                std::cerr << "relay: " << mapping.failure << '\n';
            } else if (mapping.external_ip.empty()) {
                status.note = "YOUR ROUTER DID NOT GIVE ITS ADDRESS. ONLY YOUR NETWORK CAN JOIN.";
            } else if (net::private_ipv4(mapping.external_ip)) {
                // The router's own internet side is private: another router
                // or the provider's NAT sits beyond it, out of our reach.
                status.note = "YOUR ROUTER IS BEHIND ANOTHER ONE. ONLY YOUR NETWORK CAN JOIN.";
            } else {
                link.host = mapping.external_ip;
                link.port = mapping.external_port;
                status.lan_only = false;
            }
            if (mapping.ok)
                std::cerr << "relay: " << mapping.method << " forwards TCP " << mapping.external_port << " to "
                          << local << ':' << bound << ", router address " << mapping.external_ip << '\n';
        } else {
            status.note = "PORT FORWARDING IS OFF. ONLY YOUR NETWORK CAN JOIN.";
        }
    }
    status.link = net::format_link(link);
    status.local_port = bound;
    if (!net::write_relay_status(status_path, status)) {
        relay::unmap_port(mapping, options);
        net::sockets::close_socket(listen_fd);
        std::cerr << "relay: cannot write " << status_path.string() << '\n';
        return 1;
    }
    std::cerr << "relay: listening on TCP " << bound << ", link " << status.link << '\n';
    if (!status.lan_only && !status.home_link.empty())
        std::cerr << "relay: same network link " << status.home_link << '\n';

    const int result = net::run_relay(listen_fd, token, host_wait, &stop_requested);
    net::sockets::close_socket(listen_fd);
    std::cerr << "relay: "
              << (result == 0   ? "the match ended"
                  : result == 1 ? "no match: the host did not come, or left before a player joined"
                                : "stopped")
              << '\n';
    if (mapping.ok)
        std::cerr << "relay: " << (relay::unmap_port(mapping, options) ? "the router closed TCP " : "the router did not confirm closing TCP ")
                  << mapping.external_port << '\n';
    return result < 0 ? 1 : 0;
}
