// SPDX-License-Identifier: GPL-3.0-or-later
#include "portmap.hpp"

#include "relay.hpp"
#include "sockets.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstring>
#include <fstream>
#include <random>
#include <sstream>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
using socklen_t = int;
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <net/route.h>
#include <sys/sysctl.h>
#endif
#endif

namespace am3d::relay {

namespace sk = am3d::net::sockets;

namespace {

std::string lower(std::string_view text) {
    std::string out(text);
    for (char& c : out) c = char(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

std::uint16_t get16(const std::uint8_t* p) { return std::uint16_t(p[0] << 8 | p[1]); }
std::uint32_t get32(const std::uint8_t* p) {
    return std::uint32_t(p[0]) << 24 | std::uint32_t(p[1]) << 16 | std::uint32_t(p[2]) << 8 | p[3];
}
void put16(std::uint8_t* p, std::uint16_t v) {
    p[0] = std::uint8_t(v >> 8);
    p[1] = std::uint8_t(v);
}
void put32(std::uint8_t* p, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) p[i] = std::uint8_t(v >> (24 - 8 * i));
}

std::string ipv4_text(std::uint32_t address) {
    return std::to_string(address >> 24) + "." + std::to_string(address >> 16 & 0xff) + "." +
           std::to_string(address >> 8 & 0xff) + "." + std::to_string(address & 0xff);
}

bool ipv4_value(const std::string& text, std::uint32_t* out) {
    in_addr addr{};
    if (inet_pton(AF_INET, text.c_str(), &addr) != 1) return false;
    *out = ntohl(addr.s_addr);
    return true;
}

// A UDP socket connected to host:port, or -1.
int udp_to(const std::string& host, std::uint16_t port) {
    if (!sk::startup()) return -1;
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (inet_pton(AF_INET, host.c_str(), &addr.sin_addr) != 1) return -1;
    const int fd = int(socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP));
    if (fd < 0) return -1;
    if (connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof addr) != 0) {
        sk::close_socket(fd);
        return -1;
    }
    return fd;
}

// Sends request and waits for an answer, resending as RFC 6886 asks:
// 250 ms, then twice as long each time, within wait_ms in all.
template <typename Check>
bool ask_udp(const std::string& host, std::uint16_t port, const std::uint8_t* request, std::size_t size,
             int wait_ms, Check check) {
    const int fd = udp_to(host, port);
    if (fd < 0) return false;
    bool answered = false;
    int timeout = 250, spent = 0;
    while (!answered && spent < wait_ms) {
        send(fd, reinterpret_cast<const char*>(request), int(size), 0);
        const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout);
        for (;;) {
            const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(until - std::chrono::steady_clock::now());
            if (left.count() <= 0 || sk::wait_ready(fd, int(left.count()), false) != 1) break;
            std::uint8_t reply[1100];
            const int got = recv(fd, reinterpret_cast<char*>(reply), sizeof reply, 0);
            if (got > 0 && check(reply, std::size_t(got))) {
                answered = true;
                break;
            }
        }
        spent += timeout;
        timeout *= 2;
    }
    sk::close_socket(fd);
    return answered;
}

// One HTTP request over a fresh connection. The status code, or 0.
int http(const Url& url, const std::string& method, const std::string& headers, const std::string& body,
         std::string* reply_body, int wait_ms) {
    const int fd = sk::connect_to(url.host.c_str(), url.port, wait_ms);
    if (fd < 0) return 0;
    std::ostringstream request;
    request << method << ' ' << url.path << " HTTP/1.1\r\nHost: " << url.host << ':' << url.port
            << "\r\nConnection: close\r\nUser-Agent: am3d-relay\r\n" << headers;
    if (!body.empty() || method == "POST") request << "Content-Length: " << body.size() << "\r\n";
    request << "\r\n" << body;
    const std::string text = request.str();
    std::string reply;
    if (sk::send_all(fd, text.data(), text.size()) == 0) {
        const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(wait_ms);
        char buffer[4096];
        for (;;) {
            const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(until - std::chrono::steady_clock::now());
            if (left.count() <= 0 || sk::wait_ready(fd, int(left.count()), false) != 1) break;
            const int got = recv(fd, buffer, sizeof buffer, 0);
            if (got <= 0) break;
            reply.append(buffer, std::size_t(got));
            if (reply.size() > (1u << 20)) break;
        }
    }
    sk::close_socket(fd);
    const auto end = reply.find("\r\n\r\n");
    int status = 0;
    if (reply.compare(0, 5, "HTTP/") != 0 || end == std::string::npos ||
        std::sscanf(reply.c_str(), "HTTP/%*s %d", &status) != 1)
        return 0;
    const std::string head = lower(reply.substr(0, end));
    std::string content = reply.substr(end + 4);
    if (head.find("transfer-encoding: chunked") != std::string::npos) content = dechunk(content);
    if (reply_body) *reply_body = content;
    return status;
}

std::string soap(const std::string& service, const std::string& action, const std::string& arguments) {
    return "<?xml version=\"1.0\"?>\r\n<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" "
           "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body><u:" + action + " xmlns:u=\"" +
           service + "\">" + arguments + "</u:" + action + "></s:Body></s:Envelope>\r\n";
}

int soap_call(const UpnpService& service, const std::string& action, const std::string& arguments,
              std::string* reply, int wait_ms) {
    const auto url = parse_url(service.control_url);
    if (!url) return 0;
    const std::string headers = "Content-Type: text/xml; charset=\"utf-8\"\r\nSOAPAction: \"" + service.type + "#" +
                                action + "\"\r\n";
    return http(*url, "POST", headers, soap(service.type, action, arguments), reply, wait_ms);
}

std::vector<std::string> ssdp_search(const PortmapOptions& options) {
    std::vector<std::string> locations;
    // Not connected: routers answer from their own address, not the
    // multicast one.
    sockaddr_in to{};
    to.sin_family = AF_INET;
    to.sin_port = htons(options.ssdp_port);
    if (!sk::startup() || inet_pton(AF_INET, options.ssdp_address.c_str(), &to.sin_addr) != 1) return locations;
    const int fd = int(socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP));
    if (fd < 0) return locations;
    for (const char* target : {"urn:schemas-upnp-org:device:InternetGatewayDevice:1",
                               "urn:schemas-upnp-org:service:WANIPConnection:1",
                               "urn:schemas-upnp-org:device:InternetGatewayDevice:2"}) {
        const std::string request = std::string("M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\n"
                                                "MAN: \"ssdp:discover\"\r\nMX: 2\r\nST: ") + target + "\r\n\r\n";
        sendto(fd, request.data(), int(request.size()), 0, reinterpret_cast<const sockaddr*>(&to), sizeof to);
    }
    const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(options.wait_ms);
    for (;;) {
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(until - std::chrono::steady_clock::now());
        if (left.count() <= 0 || sk::wait_ready(fd, int(left.count()), false) != 1) break;
        char reply[2048];
        const int got = recv(fd, reply, sizeof reply - 1, 0);
        if (got <= 0) continue;
        if (auto location = ssdp_location(std::string_view(reply, std::size_t(got))))
            if (std::find(locations.begin(), locations.end(), *location) == locations.end())
                locations.push_back(*location);
        // The first router to answer is enough once a moment has passed.
        if (!locations.empty() && left.count() < options.wait_ms / 2) break;
    }
    sk::close_socket(fd);
    return locations;
}

bool try_upnp(Mapping& m, const PortmapOptions& options) {
    const auto locations = ssdp_search(options);
    if (locations.empty()) {
        m.failure += "UPnP: no router answered. ";
        return false;
    }
    for (const auto& location : locations) {
        const auto url = parse_url(location);
        std::string description;
        if (!url || http(*url, "GET", "", "", &description, options.wait_ms) != 200) continue;
        const auto service = find_wan_service(description, location);
        if (!service) continue;
        for (std::uint16_t offset = 0; offset < 5; ++offset) {
            const std::uint16_t external = std::uint16_t(m.internal_port + offset);
            std::uint32_t lease = options.lease;
            for (int attempt = 0; attempt < 2; ++attempt) {
                const std::string arguments =
                    "<NewRemoteHost></NewRemoteHost><NewExternalPort>" + std::to_string(external) +
                    "</NewExternalPort><NewProtocol>TCP</NewProtocol><NewInternalPort>" +
                    std::to_string(m.internal_port) + "</NewInternalPort><NewInternalClient>" + m.local_ip +
                    "</NewInternalClient><NewEnabled>1</NewEnabled><NewPortMappingDescription>Army Men 3D"
                    "</NewPortMappingDescription><NewLeaseDuration>" + std::to_string(lease) +
                    "</NewLeaseDuration>";
                std::string reply;
                const int status = soap_call(*service, "AddPortMapping", arguments, &reply, options.wait_ms);
                if (status == 200) {
                    std::string address_reply;
                    soap_call(*service, "GetExternalIPAddress", "", &address_reply, options.wait_ms);
                    m.ok = true;
                    m.method = "UPnP";
                    m.external_port = external;
                    m.external_ip = xml_value(address_reply, "NewExternalIPAddress").value_or("");
                    m.upnp_control_url = service->control_url;
                    m.upnp_service = service->type;
                    return true;
                }
                const std::string code = xml_value(reply, "errorCode").value_or("");
                // 725: this router only keeps ports for good.
                if (code == "725" && lease != 0) {
                    lease = 0;
                    continue;
                }
                m.failure += "UPnP: AddPortMapping " + std::to_string(status) + " " + code + ". ";
                // 718: another computer has that port; try the next.
                if (code != "718") return false;
                break;
            }
        }
    }
    if (m.failure.empty()) m.failure += "UPnP: no internet gateway service. ";
    return false;
}

bool try_natpmp(Mapping& m, const PortmapOptions& options) {
    const auto request = natpmp_map_request(m.internal_port, m.internal_port, options.lease);
    std::optional<std::uint16_t> external;
    if (!ask_udp(m.gateway, options.pmp_port, request.data(), request.size(), options.wait_ms,
                 [&](const std::uint8_t* data, std::size_t size) {
                     external = natpmp_map_reply(data, size);
                     return external.has_value();
                 })) {
        m.failure += "NAT-PMP: no mapping. ";
        return false;
    }
    const std::uint8_t address_request[2] = {0, 0};
    std::optional<std::string> address;
    ask_udp(m.gateway, options.pmp_port, address_request, 2, options.wait_ms,
            [&](const std::uint8_t* data, std::size_t size) {
                address = natpmp_address_reply(data, size);
                return address.has_value();
            });
    m.ok = true;
    m.method = "NAT-PMP";
    m.external_port = *external;
    m.external_ip = address.value_or("");
    return true;
}

bool try_pcp(Mapping& m, const PortmapOptions& options) {
    std::random_device device;
    for (auto& byte : m.pcp_nonce) byte = std::uint8_t(device());
    const auto request = pcp_map_request(m.local_ip, m.pcp_nonce, m.internal_port, m.internal_port, options.lease);
    std::optional<PcpReply> reply;
    if (!ask_udp(m.gateway, options.pmp_port, request.data(), request.size(), options.wait_ms,
                 [&](const std::uint8_t* data, std::size_t size) {
                     reply = pcp_map_reply(data, size, m.pcp_nonce);
                     return reply.has_value();
                 })) {
        m.failure += "PCP: no mapping. ";
        return false;
    }
    m.ok = true;
    m.method = "PCP";
    m.external_port = reply->external_port;
    m.external_ip = reply->external_ip;
    return true;
}

}  // namespace

Mapping map_port(std::uint16_t internal_port, const std::string& local_ip, const PortmapOptions& options) {
    Mapping m;
    m.internal_port = internal_port;
    m.local_ip = local_ip;
    m.gateway = options.gateway.empty() ? default_gateway() : options.gateway;
    if (options.try_upnp && try_upnp(m, options)) return m;
    if (m.gateway.empty()) {
        m.failure += "No default gateway for NAT-PMP or PCP. ";
        return m;
    }
    if (options.try_natpmp && try_natpmp(m, options)) return m;
    if (options.try_pcp && try_pcp(m, options)) return m;
    return m;
}

bool unmap_port(const Mapping& m, const PortmapOptions& options) {
    if (!m.ok) return false;
    const int wait = (std::min)(options.wait_ms, 1000);
    if (m.method == "UPnP") {
        const UpnpService service{m.upnp_service, m.upnp_control_url};
        return soap_call(service, "DeletePortMapping",
                         "<NewRemoteHost></NewRemoteHost><NewExternalPort>" + std::to_string(m.external_port) +
                             "</NewExternalPort><NewProtocol>TCP</NewProtocol>",
                         nullptr, wait) == 200;
    }
    // NAT-PMP and PCP: the reply to a lifetime of 0, with result 0.
    if (m.method == "NAT-PMP") {
        const auto request = natpmp_map_request(m.internal_port, 0, 0);
        return ask_udp(m.gateway, options.pmp_port, request.data(), request.size(), wait,
                       [](const std::uint8_t* data, std::size_t size) {
                           return size >= 4 && data[1] == 130 && data[2] == 0 && data[3] == 0;
                       });
    }
    if (m.method == "PCP") {
        const auto request = pcp_map_request(m.local_ip, m.pcp_nonce, m.internal_port, 0, 0);
        return ask_udp(m.gateway, options.pmp_port, request.data(), request.size(), wait,
                       [](const std::uint8_t* data, std::size_t size) {
                           return size >= 4 && data[1] == 0x81 && data[3] == 0;
                       });
    }
    return false;
}

std::string local_address(const std::string& toward) {
    // Connecting a UDP socket picks the route without sending anything.
    const int fd = udp_to(toward, 9);
    if (fd < 0) return {};
    sockaddr_in addr{};
    socklen_t length = sizeof addr;
    std::string out;
    if (getsockname(fd, reinterpret_cast<sockaddr*>(&addr), &length) == 0)
        out = ipv4_text(ntohl(addr.sin_addr.s_addr));
    sk::close_socket(fd);
    return out == "0.0.0.0" ? std::string() : out;
}

std::string default_gateway() {
#if defined(_WIN32)
    if (!sk::startup()) return {};
    MIB_IPFORWARDROW row{};
    // The best route toward an internet address; no packet is sent.
    if (GetBestRoute(htonl(0x01010101u), 0, &row) != NO_ERROR || row.dwForwardNextHop == 0) return {};
    return ipv4_text(ntohl(row.dwForwardNextHop));
#elif defined(__APPLE__)
    int mib[6] = {CTL_NET, PF_ROUTE, 0, AF_INET, NET_RT_FLAGS, RTF_GATEWAY};
    std::size_t size = 0;
    if (sysctl(mib, 6, nullptr, &size, nullptr, 0) != 0 || size == 0) return {};
    std::vector<char> table(size);
    if (sysctl(mib, 6, table.data(), &size, nullptr, 0) != 0) return {};
    for (std::size_t at = 0; at + sizeof(rt_msghdr) <= size;) {
        const auto* header = reinterpret_cast<const rt_msghdr*>(table.data() + at);
        if (header->rtm_msglen == 0) break;
        const char* address = table.data() + at + sizeof(rt_msghdr);
        sockaddr_in destination{}, gateway{};
        bool have_destination = false, have_gateway = false;
        for (int bit = 0; bit < RTAX_MAX && address < table.data() + at + header->rtm_msglen; ++bit) {
            if (!(header->rtm_addrs & (1 << bit))) continue;
            const auto* sa = reinterpret_cast<const sockaddr*>(address);
            if (bit == RTAX_DST && sa->sa_family == AF_INET) {
                std::memcpy(&destination, sa, sizeof destination);
                have_destination = true;
            } else if (bit == RTAX_GATEWAY && sa->sa_family == AF_INET) {
                std::memcpy(&gateway, sa, sizeof gateway);
                have_gateway = true;
            }
            const std::size_t length = sa->sa_len ? sa->sa_len : sizeof(std::uint32_t);
            address += (length + sizeof(std::uint32_t) - 1) & ~(sizeof(std::uint32_t) - 1);
        }
        if (have_destination && have_gateway && destination.sin_addr.s_addr == 0)
            return ipv4_text(ntohl(gateway.sin_addr.s_addr));
        at += header->rtm_msglen;
    }
    return {};
#else
    std::ifstream routes("/proc/net/route");
    std::string line;
    std::getline(routes, line);
    while (std::getline(routes, line)) {
        std::istringstream fields(line);
        std::string name, destination, gateway;
        unsigned flags = 0;
        fields >> name >> destination >> gateway >> std::hex >> flags;
        // RTF_GATEWAY is 2. The words are in the machine's byte order.
        if (destination == "00000000" && (flags & 2u)) {
            const std::uint32_t value = std::uint32_t(std::stoul(gateway, nullptr, 16));
            return ipv4_text(ntohl(value));
        }
    }
    return {};
#endif
}

std::optional<std::string> ssdp_location(std::string_view response) {
    std::istringstream lines{std::string(response)};
    std::string line;
    std::getline(lines, line);
    if (lower(line).find(" 200") == std::string::npos) return std::nullopt;
    while (std::getline(lines, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const auto colon = line.find(':');
        if (colon == std::string::npos || lower(line.substr(0, colon)) != "location") continue;
        std::string value = line.substr(colon + 1);
        value.erase(0, value.find_first_not_of(" \t"));
        if (!value.empty()) return value;
    }
    return std::nullopt;
}

std::optional<std::string> xml_value(std::string_view xml, std::string_view tag) {
    std::size_t at = 0;
    for (;;) {
        const auto open = xml.find('<', at);
        if (open == std::string_view::npos) return std::nullopt;
        const auto close = xml.find('>', open);
        if (close == std::string_view::npos) return std::nullopt;
        std::string_view name = xml.substr(open + 1, close - open - 1);
        at = close + 1;
        if (name.empty() || name[0] == '/' || name[0] == '?' || name[0] == '!') continue;
        name = name.substr(0, name.find_first_of(" \t\r\n/"));
        const auto colon = name.find(':');
        const std::string_view local = colon == std::string_view::npos ? name : name.substr(colon + 1);
        if (lower(local) != lower(tag)) continue;
        if (xml[close - 1] == '/') return std::string();
        const auto end = xml.find('<', at);
        if (end == std::string_view::npos) return std::nullopt;
        std::string value(xml.substr(at, end - at));
        value.erase(0, value.find_first_not_of(" \t\r\n"));
        value.erase(value.find_last_not_of(" \t\r\n") + 1);
        return value;
    }
}

std::optional<Url> parse_url(std::string_view url) {
    if (lower(url.substr(0, 7)) != "http://") return std::nullopt;
    url.remove_prefix(7);
    const auto slash = url.find('/');
    const std::string_view authority = url.substr(0, slash);
    Url out;
    out.path = slash == std::string_view::npos ? "/" : std::string(url.substr(slash));
    const auto colon = authority.find(':');
    out.host = std::string(authority.substr(0, colon));
    if (colon != std::string_view::npos) {
        const std::string port(authority.substr(colon + 1));
        if (port.empty() || port.size() > 5 || port.find_first_not_of("0123456789") != std::string::npos)
            return std::nullopt;
        const unsigned long value = std::stoul(port);
        if (value == 0 || value > 65535) return std::nullopt;
        out.port = std::uint16_t(value);
    }
    std::uint32_t address = 0;
    if (!ipv4_value(out.host, &address)) return std::nullopt;
    return out;
}

std::string dechunk(std::string_view body) {
    std::string out;
    std::size_t at = 0;
    while (at < body.size()) {
        const auto line_end = body.find("\r\n", at);
        if (line_end == std::string_view::npos) break;
        const std::string size_text(body.substr(at, line_end - at));
        std::size_t size = 0;
        try {
            size = std::stoul(size_text, nullptr, 16);
        } catch (...) {
            break;
        }
        at = line_end + 2;
        if (size == 0 || at + size > body.size()) break;
        out.append(body.substr(at, size));
        at += size + 2;
    }
    return out;
}

std::optional<UpnpService> find_wan_service(std::string_view description, std::string_view location) {
    const auto base_url = parse_url(location);
    if (!base_url) return std::nullopt;
    // Each <service> block names its type and control URL.
    for (std::size_t at = 0;;) {
        const auto start = lower(description.substr(at)).find("<service>");
        if (start == std::string::npos) return std::nullopt;
        const std::size_t open = at + start;
        const auto finish = lower(description.substr(open)).find("</service>");
        if (finish == std::string::npos) return std::nullopt;
        const std::string_view block = description.substr(open, finish);
        at = open + finish + 10;
        const auto type = xml_value(block, "serviceType");
        const auto control = xml_value(block, "controlURL");
        if (!type || !control) continue;
        if (type->find(":WANIPConnection:") == std::string::npos &&
            type->find(":WANPPPConnection:") == std::string::npos)
            continue;
        std::string url = *control;
        if (lower(url).rfind("http://", 0) != 0) {
            // Relative to URLBase when there is one, else to the location.
            auto base = xml_value(description, "URLBase");
            std::string root = base && !base->empty() ? *base
                                                      : "http://" + base_url->host + ":" + std::to_string(base_url->port);
            while (!root.empty() && root.back() == '/') root.pop_back();
            url = root + (url.empty() || url[0] != '/' ? "/" : "") + url;
        }
        return UpnpService{*type, url};
    }
}

std::array<std::uint8_t, 12> natpmp_map_request(std::uint16_t internal_port, std::uint16_t external_port,
                                                std::uint32_t lifetime) {
    std::array<std::uint8_t, 12> out{};
    out[0] = 0;  // version
    out[1] = 2;  // map TCP
    put16(&out[4], internal_port);
    put16(&out[6], external_port);
    put32(&out[8], lifetime);
    return out;
}

std::optional<std::uint16_t> natpmp_map_reply(const std::uint8_t* data, std::size_t size) {
    if (size < 16 || data[0] != 0 || data[1] != 130 || get16(data + 2) != 0) return std::nullopt;
    return get16(data + 10);
}

std::optional<std::string> natpmp_address_reply(const std::uint8_t* data, std::size_t size) {
    if (size < 12 || data[0] != 0 || data[1] != 128 || get16(data + 2) != 0) return std::nullopt;
    return ipv4_text(get32(data + 8));
}

namespace {

void put_mapped_ipv4(std::uint8_t* out, std::uint32_t address) {
    std::memset(out, 0, 16);
    out[10] = out[11] = 0xff;
    put32(out + 12, address);
}

}  // namespace

std::array<std::uint8_t, 60> pcp_map_request(const std::string& client_ip, const std::array<std::uint8_t, 12>& nonce,
                                             std::uint16_t internal_port, std::uint16_t external_port,
                                             std::uint32_t lifetime) {
    std::array<std::uint8_t, 60> out{};
    out[0] = 2;  // version
    out[1] = 1;  // MAP request
    put32(&out[4], lifetime);
    std::uint32_t client = 0;
    ipv4_value(client_ip, &client);
    put_mapped_ipv4(&out[8], client);
    std::memcpy(&out[24], nonce.data(), 12);
    out[36] = 6;  // TCP
    put16(&out[40], internal_port);
    put16(&out[42], external_port);
    put_mapped_ipv4(&out[44], 0);
    return out;
}

std::optional<PcpReply> pcp_map_reply(const std::uint8_t* data, std::size_t size,
                                      const std::array<std::uint8_t, 12>& nonce) {
    if (size < 60 || data[0] != 2 || data[1] != 0x81 || data[3] != 0 ||
        std::memcmp(data + 24, nonce.data(), 12) != 0 || data[36] != 6)
        return std::nullopt;
    PcpReply reply;
    reply.external_port = get16(data + 42);
    reply.external_ip = ipv4_text(get32(data + 56));
    return reply;
}

}  // namespace am3d::relay
