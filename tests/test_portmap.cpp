// SPDX-License-Identifier: GPL-3.0-or-later
// Router port forwarding for the relay: the UPnP, NAT-PMP and PCP messages,
// and each method against a pretend router on this computer.
#include "portmap.hpp"
#include "sockets.hpp"

#include <atomic>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
using socklen_t = int;
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#endif

using namespace am3d::relay;
namespace sk = am3d::net::sockets;

namespace {

int failures = 0;

void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++failures;
    }
}

const char* kDescription =
    "<?xml version=\"1.0\"?><root xmlns=\"urn:schemas-upnp-org:device-1-0\"><device>"
    "<serviceList><service><serviceType>urn:schemas-upnp-org:service:Layer3Forwarding:1</serviceType>"
    "<controlURL>/l3f</controlURL></service></serviceList><deviceList><device><deviceList><device>"
    "<serviceList><service><serviceType>urn:schemas-upnp-org:service:WANIPConnection:1</serviceType>"
    "<serviceId>urn:upnp-org:serviceId:WANIPConn1</serviceId><controlURL>/ctl/IPConn</controlURL>"
    "</service></serviceList></device></deviceList></device></deviceList></device></root>";

void messages() {
    check(ssdp_location("HTTP/1.1 200 OK\r\nCACHE-CONTROL: max-age=120\r\nlocation:  http://192.168.1.1:5000/rootDesc.xml\r\n"
                        "ST: urn:schemas-upnp-org:device:InternetGatewayDevice:1\r\n\r\n") ==
              std::optional<std::string>("http://192.168.1.1:5000/rootDesc.xml"),
          "SSDP location");
    check(!ssdp_location("NOTIFY * HTTP/1.1\r\nLOCATION: http://x/\r\n\r\n"), "SSDP notify ignored");
    check(xml_value("<s:Body><u:R><NewExternalIPAddress> 203.0.113.9 </NewExternalIPAddress></u:R>",
                    "NewExternalIPAddress") == std::optional<std::string>("203.0.113.9"),
          "XML value with prefixes");
    check(xml_value("<a><NewRemoteHost/></a>", "NewRemoteHost") == std::optional<std::string>(""), "empty element");
    check(!xml_value("<a></a>", "b"), "missing element");
    const auto url = parse_url("http://192.168.1.1:5000/ctl/IPConn");
    check(url && url->host == "192.168.1.1" && url->port == 5000 && url->path == "/ctl/IPConn", "URL");
    check(parse_url("http://10.0.0.1")->path == "/" && parse_url("http://10.0.0.1")->port == 80, "URL defaults");
    check(!parse_url("https://10.0.0.1/") && !parse_url("http://router.local/"), "URLs refused");
    check(dechunk("5\r\nhello\r\n6\r\n world\r\n0\r\n\r\n") == "hello world", "chunked body");
    const auto service = find_wan_service(kDescription, "http://192.168.1.1:5000/rootDesc.xml");
    check(service && service->type == "urn:schemas-upnp-org:service:WANIPConnection:1" &&
              service->control_url == "http://192.168.1.1:5000/ctl/IPConn",
          "WAN service from the description");
    const std::string with_base = std::string("<root><URLBase>http://192.168.1.254:49152/</URLBase>") + kDescription + "</root>";
    check(find_wan_service(with_base, "http://192.168.1.1:5000/d.xml")->control_url ==
              "http://192.168.1.254:49152/ctl/IPConn",
          "control URL against URLBase");

    const auto pmp = natpmp_map_request(47391, 47391, 3600);
    const std::uint8_t want_pmp[12] = {0, 2, 0, 0, 0xb9, 0x1f, 0xb9, 0x1f, 0, 0, 0x0e, 0x10};
    check(std::memcmp(pmp.data(), want_pmp, 12) == 0, "NAT-PMP map request");
    const std::uint8_t pmp_reply[16] = {0, 130, 0, 0, 0, 0, 0, 1, 0xb9, 0x1f, 0xb9, 0x20, 0, 0, 0x0e, 0x10};
    check(natpmp_map_reply(pmp_reply, 16) == std::optional<std::uint16_t>(47392), "NAT-PMP map reply");
    std::uint8_t refused[16];
    std::memcpy(refused, pmp_reply, 16);
    refused[3] = 2;
    check(!natpmp_map_reply(refused, 16), "NAT-PMP refusal");
    const std::uint8_t address[12] = {0, 128, 0, 0, 0, 0, 0, 1, 203, 0, 113, 9};
    check(natpmp_address_reply(address, 12) == std::optional<std::string>("203.0.113.9"), "NAT-PMP address");

    std::array<std::uint8_t, 12> nonce{};
    for (std::size_t i = 0; i < 12; ++i) nonce[i] = std::uint8_t(i + 1);
    const auto pcp = pcp_map_request("192.168.1.20", nonce, 47391, 47391, 3600);
    check(pcp[0] == 2 && pcp[1] == 1 && pcp[18] == 0xff && pcp[19] == 0xff && pcp[20] == 192 && pcp[23] == 20 &&
              pcp[36] == 6 && pcp[40] == 0xb9 && pcp[41] == 0x1f && std::memcmp(&pcp[24], nonce.data(), 12) == 0,
          "PCP map request");
    std::array<std::uint8_t, 60> reply{};
    reply[0] = 2;
    reply[1] = 0x81;
    std::memcpy(&reply[24], nonce.data(), 12);
    reply[36] = 6;
    reply[42] = 0xb9;
    reply[43] = 0x21;
    reply[54] = reply[55] = 0xff;
    reply[56] = 203;
    reply[57] = 0;
    reply[58] = 113;
    reply[59] = 9;
    const auto parsed = pcp_map_reply(reply.data(), reply.size(), nonce);
    check(parsed && parsed->external_port == 47393 && parsed->external_ip == "203.0.113.9", "PCP map reply");
    nonce[0] ^= 1;
    check(!pcp_map_reply(reply.data(), reply.size(), nonce), "PCP reply for another request");
}

// A pretend NAT-PMP and PCP router on a UDP port of this computer.
struct UdpRouter {
    int fd = -1;
    std::uint16_t port = 0;
    bool speaks_natpmp = true;
    std::atomic<bool> done{false};
    std::mutex mutex;
    std::vector<std::uint32_t> lifetimes;
    std::thread thread;

    explicit UdpRouter(bool natpmp) : speaks_natpmp(natpmp) {
        fd = int(socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP));
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof addr);
        socklen_t length = sizeof addr;
        getsockname(fd, reinterpret_cast<sockaddr*>(&addr), &length);
        port = ntohs(addr.sin_port);
        thread = std::thread([this] { serve(); });
    }
    ~UdpRouter() {
        done = true;
        thread.join();
        sk::close_socket(fd);
    }
    void serve() {
        while (!done) {
            if (sk::wait_ready(fd, 50, false) != 1) continue;
            std::uint8_t in[1100], out[60]{};
            sockaddr_in from{};
            socklen_t length = sizeof from;
            const int got = recvfrom(fd, reinterpret_cast<char*>(in), sizeof in, 0, reinterpret_cast<sockaddr*>(&from), &length);
            if (got < 2) continue;
            int size = 0;
            if (in[0] == 0 && !speaks_natpmp) {
                // A PCP-only router answers NAT-PMP with an unsupported version.
                out[0] = 2;
                out[1] = std::uint8_t(0x80 | in[1]);
                out[3] = 1;
                size = 24;
            } else if (in[0] == 0 && in[1] == 0) {
                const std::uint8_t reply[12] = {0, 128, 0, 0, 0, 0, 0, 1, 203, 0, 113, 9};
                std::memcpy(out, reply, 12);
                size = 12;
            } else if (in[0] == 0 && in[1] == 2 && got >= 12) {
                out[1] = 130;
                std::memcpy(out + 8, in + 4, 4);
                std::memcpy(out + 12, in + 8, 4);
                size = 16;
                std::lock_guard<std::mutex> lock(mutex);
                lifetimes.push_back(std::uint32_t(in[8]) << 24 | std::uint32_t(in[9]) << 16 | in[10] << 8 | in[11]);
            } else if (in[0] == 2 && in[1] == 1 && got >= 60) {
                std::memcpy(out, in, 60);
                out[1] = 0x81;
                out[3] = 0;
                out[42] = in[40];
                out[43] = in[41];
                const std::uint8_t external[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 198, 51, 100, 4};
                std::memcpy(out + 44, external, 16);
                size = 60;
                std::lock_guard<std::mutex> lock(mutex);
                lifetimes.push_back(std::uint32_t(in[4]) << 24 | std::uint32_t(in[5]) << 16 | in[6] << 8 | in[7]);
            }
            if (size) sendto(fd, reinterpret_cast<const char*>(out), size, 0, reinterpret_cast<sockaddr*>(&from), length);
        }
    }
};

void natpmp_and_pcp() {
    PortmapOptions options;
    options.try_upnp = false;
    options.gateway = "127.0.0.1";
    options.wait_ms = 1000;
    {
        UdpRouter router(true);
        options.pmp_port = router.port;
        const auto mapping = map_port(47391, "127.0.0.1", options);
        check(mapping.ok && mapping.method == "NAT-PMP" && mapping.external_port == 47391 &&
                  mapping.external_ip == "203.0.113.9",
              "NAT-PMP maps the port");
        check(unmap_port(mapping, options), "NAT-PMP confirms the removal");
        std::lock_guard<std::mutex> lock(router.mutex);
        check(router.lifetimes.size() == 2 && router.lifetimes[0] == 3600 && router.lifetimes[1] == 0,
              "NAT-PMP removes the port");
    }
    {
        UdpRouter router(false);
        options.pmp_port = router.port;
        const auto mapping = map_port(47391, "127.0.0.1", options);
        check(mapping.ok && mapping.method == "PCP" && mapping.external_port == 47391 &&
                  mapping.external_ip == "198.51.100.4",
              "PCP maps the port after NAT-PMP fails");
        check(unmap_port(mapping, options), "PCP confirms the removal");
        std::lock_guard<std::mutex> lock(router.mutex);
        check(router.lifetimes.size() == 2 && router.lifetimes[1] == 0, "PCP removes the port");
    }
}

// A pretend UPnP router: an SSDP answer on UDP and its HTTP service.
void upnp() {
    std::uint16_t http_port = 0;
    const int http = sk::listen_on(nullptr, &http_port);
    std::vector<std::string> actions;
    std::atomic<bool> done{false};
    std::thread web([&] {
        bool refused_lease = false;
        while (!done) {
            if (sk::wait_ready(http, 50, false) != 1) continue;
            const int fd = sk::accept_from(http);
            std::string request;
            char buffer[4096];
            while (request.find("\r\n\r\n") == std::string::npos) {
                const int got = recv(fd, buffer, sizeof buffer, 0);
                if (got <= 0) break;
                request.append(buffer, std::size_t(got));
            }
            const auto head_end = request.find("\r\n\r\n");
            std::size_t length = 0;
            if (const auto at = request.find("Content-Length: "); at != std::string::npos)
                length = std::stoul(request.substr(at + 16));
            while (head_end != std::string::npos && request.size() < head_end + 4 + length) {
                const int got = recv(fd, buffer, sizeof buffer, 0);
                if (got <= 0) break;
                request.append(buffer, std::size_t(got));
            }
            std::string reply;
            if (request.rfind("GET /desc.xml", 0) == 0) {
                std::string body = kDescription;
                char size[16];
                std::snprintf(size, sizeof size, "%zx", body.size());
                reply = "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n" + std::string(size) + "\r\n" + body +
                        "\r\n0\r\n\r\n";
            } else if (request.find("#AddPortMapping") != std::string::npos) {
                actions.push_back(request.find("<NewLeaseDuration>0<") != std::string::npos ? "add for good" : "add");
                if (!refused_lease) {
                    refused_lease = true;
                    reply = "HTTP/1.1 500 Internal Server Error\r\n\r\n<s:Envelope><s:Body><s:Fault><detail><UPnPError>"
                            "<errorCode>725</errorCode></UPnPError></detail></s:Fault></s:Body></s:Envelope>";
                } else {
                    reply = "HTTP/1.1 200 OK\r\n\r\n<s:Envelope/>";
                }
            } else if (request.find("#GetExternalIPAddress") != std::string::npos) {
                reply = "HTTP/1.1 200 OK\r\n\r\n<s:Envelope><s:Body><u:GetExternalIPAddressResponse>"
                        "<NewExternalIPAddress>203.0.113.77</NewExternalIPAddress></u:GetExternalIPAddressResponse>"
                        "</s:Body></s:Envelope>";
            } else if (request.find("#DeletePortMapping") != std::string::npos) {
                actions.push_back("delete");
                reply = "HTTP/1.1 200 OK\r\n\r\n";
            } else {
                reply = "HTTP/1.1 404 Not Found\r\n\r\n";
            }
            sk::send_all(fd, reply.data(), reply.size());
            sk::close_socket(fd);
        }
    });
    const int ssdp = int(socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP));
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    bind(ssdp, reinterpret_cast<sockaddr*>(&addr), sizeof addr);
    socklen_t length = sizeof addr;
    getsockname(ssdp, reinterpret_cast<sockaddr*>(&addr), &length);
    const std::uint16_t ssdp_port = ntohs(addr.sin_port);
    std::thread answer([&] {
        while (!done) {
            if (sk::wait_ready(ssdp, 50, false) != 1) continue;
            char in[1024];
            sockaddr_in from{};
            socklen_t size = sizeof from;
            if (recvfrom(ssdp, in, sizeof in, 0, reinterpret_cast<sockaddr*>(&from), &size) <= 0) continue;
            const std::string reply = "HTTP/1.1 200 OK\r\nLOCATION: http://127.0.0.1:" + std::to_string(http_port) +
                                      "/desc.xml\r\nST: urn:schemas-upnp-org:device:InternetGatewayDevice:1\r\n\r\n";
            sendto(ssdp, reply.data(), int(reply.size()), 0, reinterpret_cast<sockaddr*>(&from), size);
        }
    });
    PortmapOptions options;
    options.ssdp_address = "127.0.0.1";
    options.ssdp_port = ssdp_port;
    options.try_natpmp = options.try_pcp = false;
    options.wait_ms = 1000;
    const auto mapping = map_port(47391, "127.0.0.1", options);
    check(mapping.ok && mapping.method == "UPnP" && mapping.external_ip == "203.0.113.77" &&
              mapping.external_port == 47391,
          "UPnP maps the port");
    check(unmap_port(mapping, options), "UPnP confirms the removal");
    done = true;
    web.join();
    answer.join();
    sk::close_socket(http);
    sk::close_socket(ssdp);
    check(actions == std::vector<std::string>{"add", "add for good", "delete"},
          "UPnP retries a router that keeps ports for good, then removes it");
}

}  // namespace

int main() {
    if (!sk::startup()) return 1;
    messages();
    natpmp_and_pcp();
    upnp();
    if (failures) return 1;
    std::printf("test_portmap: ok\n");
    return 0;
}
