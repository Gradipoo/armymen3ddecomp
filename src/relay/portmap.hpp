// SPDX-License-Identifier: GPL-3.0-or-later
// Asks the home router to forward a TCP port to this computer, so a player
// on the internet can reach the relay. Tries UPnP IGD, then NAT-PMP
// (RFC 6886), then PCP (RFC 6887), from their public specifications.
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace am3d::relay {

struct PortmapOptions {
    // The router. Empty: the default route's gateway.
    std::string gateway;
    // The port NAT-PMP and PCP answer on. Tests use another.
    std::uint16_t pmp_port = 5351;
    // Where UPnP discovery is sent. Tests use a local address.
    std::string ssdp_address = "239.255.255.250";
    std::uint16_t ssdp_port = 1900;
    // How long each method waits for its router to answer.
    int wait_ms = 2000;
    // Seconds the router keeps the port. The relay removes it when it ends.
    std::uint32_t lease = 3600;
    bool try_upnp = true, try_natpmp = true, try_pcp = true;
};

struct Mapping {
    bool ok = false;
    std::string method;  // "UPnP", "NAT-PMP" or "PCP"
    std::string external_ip;
    std::uint16_t external_port = 0;
    std::uint16_t internal_port = 0;
    std::string failure;  // why each method failed, for the log
    // What removing it needs.
    std::string upnp_control_url, upnp_service;
    std::array<std::uint8_t, 12> pcp_nonce{};
    std::string local_ip, gateway;
};

Mapping map_port(std::uint16_t internal_port, const std::string& local_ip, const PortmapOptions& options);
// True once the router confirms the port is closed again.
bool unmap_port(const Mapping& mapping, const PortmapOptions& options);

// The IPv4 gateway of the default route, or empty.
std::string default_gateway();
// The address this computer uses to reach toward (no packet is sent).
std::string local_address(const std::string& toward);

// Parts kept apart for tests.
std::optional<std::string> ssdp_location(std::string_view response);
struct UpnpService {
    std::string type, control_url;
};
// The WANIPConnection or WANPPPConnection service in a device description,
// with its control URL made absolute against the description's location.
std::optional<UpnpService> find_wan_service(std::string_view description, std::string_view location);
// The text of the first <tag> element, ignoring any namespace prefix.
std::optional<std::string> xml_value(std::string_view xml, std::string_view tag);
struct Url {
    std::string host;
    std::uint16_t port = 80;
    std::string path;
};
std::optional<Url> parse_url(std::string_view url);
// An HTTP/1.1 body with chunked transfer coding undone.
std::string dechunk(std::string_view body);

std::array<std::uint8_t, 12> natpmp_map_request(std::uint16_t internal_port, std::uint16_t external_port,
                                                std::uint32_t lifetime);
// The mapped external port, or nullopt for a failed or malformed answer.
std::optional<std::uint16_t> natpmp_map_reply(const std::uint8_t* data, std::size_t size);
std::optional<std::string> natpmp_address_reply(const std::uint8_t* data, std::size_t size);
std::array<std::uint8_t, 60> pcp_map_request(const std::string& client_ip, const std::array<std::uint8_t, 12>& nonce,
                                             std::uint16_t internal_port, std::uint16_t external_port,
                                             std::uint32_t lifetime);
struct PcpReply {
    std::uint16_t external_port = 0;
    std::string external_ip;
};
std::optional<PcpReply> pcp_map_reply(const std::uint8_t* data, std::size_t size,
                                      const std::array<std::uint8_t, 12>& nonce);

}  // namespace am3d::relay
