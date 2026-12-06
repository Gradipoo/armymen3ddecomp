// SPDX-License-Identifier: GPL-3.0-or-later
#include "lockstep.hpp"
#include "resolver.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

namespace {

int fail(int code, const char *msg) {
    std::fprintf(stderr, "%s\n", msg);
    return code;
}

bool write_file(const std::string &path, const char *bytes) {
    std::FILE *file = std::fopen(path.c_str(), "wb");
    if (!file) return false;
    const size_t n = std::strlen(bytes);
    const bool ok = std::fwrite(bytes, 1, n, file) == n;
    std::fclose(file);
    return ok;
}

void hex_to_bytes(const char *hex, std::uint8_t out[32]) {
    for (int i = 0; i < 32; i++) {
        unsigned value = 0;
        std::sscanf(hex + i * 2, "%2x", &value);
        out[i] = static_cast<std::uint8_t>(value);
    }
}

}  // namespace

int main() {
#ifdef _WIN32
    _mkdir("lockstep-fixture");
    _mkdir("lockstep-fixture/mods");
    _mkdir("lockstep-fixture/mods/DATA");
    _mkdir("lockstep-fixture/disc");
    _mkdir("lockstep-fixture/disc/DATA");
#else
    mkdir("lockstep-fixture", 0777);
    mkdir("lockstep-fixture/mods", 0777);
    mkdir("lockstep-fixture/mods/DATA", 0777);
    mkdir("lockstep-fixture/disc", 0777);
    mkdir("lockstep-fixture/disc/DATA", 0777);
#endif
    if (!write_file("lockstep-fixture/disc/DATA/MUL1.TXT", "disc-txt") ||
        !write_file("lockstep-fixture/disc/DATA/MUL1.MAP", "disc-map") ||
        !write_file("lockstep-fixture/mods/DATA/MUL1.TXT", "mod-txt")) {
        return fail(1, "write");
    }
    const char *names[] = {"DATA/MUL1.TXT", "DATA/MUL1.MAP"};
    char hex_a[65];
    char hex_b[65];
    char hex_disc[65];
    if (resolver_hash("lockstep-fixture/mods", "lockstep-fixture/disc", names, 2, hex_a) != 0)
        return fail(2, "hash a");
    if (resolver_hash("lockstep-fixture/mods", "lockstep-fixture/disc", names, 2, hex_b) != 0)
        return fail(3, "hash b");
    if (resolver_hash("lockstep-fixture/missing", "lockstep-fixture/disc", names, 2, hex_disc) != 0)
        return fail(4, "hash disc");
    if (std::strcmp(hex_a, hex_b) != 0) return fail(5, "peers");
    if (std::strcmp(hex_a, hex_disc) == 0) return fail(6, "override");

    std::uint8_t local[32];
    std::uint8_t other[32];
    hex_to_bytes(hex_a, local);
    hex_to_bytes(hex_disc, other);

    std::uint16_t port = 0;
    const int listen_fd = am3d::net::lockstep_listen(&port);
    if (listen_fd < 0 || port == 0) return fail(7, "listen");

    int host_status = 0;
    std::thread host([&] {
        const int fd = am3d::net::lockstep_accept(listen_fd);
        if (fd < 0) {
            host_status = 8;
            return;
        }
        std::uint8_t remote[32];
        if (am3d::net::lockstep_handshake(fd, local, remote) != 0) host_status = 9;
        std::uint16_t p1 = 0;
        std::uint16_t p2 = 0;
        if (host_status == 0 &&
            am3d::net::lockstep_exchange(fd, 0xffef, 0xffff, &p1, &p2) != 0) {
            host_status = 10;
        }
        if (host_status == 0 && (p1 != 0xffff || p2 != 0xffdf)) host_status = 11;
        am3d::net::lockstep_close(fd);
    });
    const int client = am3d::net::lockstep_connect("127.0.0.1", port);
    if (client < 0) {
        host.join();
        am3d::net::lockstep_close(listen_fd);
        return fail(12, "connect");
    }
    std::uint8_t remote[32];
    if (am3d::net::lockstep_handshake(client, local, remote) != 0) {
        host.join();
        am3d::net::lockstep_close(client);
        am3d::net::lockstep_close(listen_fd);
        return fail(13, "handshake");
    }
    std::uint16_t p1 = 0;
    std::uint16_t p2 = 0;
    if (am3d::net::lockstep_exchange(client, 0xffff, 0xffdf, &p1, &p2) != 0) {
        host.join();
        am3d::net::lockstep_close(client);
        am3d::net::lockstep_close(listen_fd);
        return fail(14, "exchange");
    }
    am3d::net::lockstep_close(client);
    host.join();
    am3d::net::lockstep_close(listen_fd);
    if (host_status != 0) return host_status;
    if (p1 != 0xffef || p2 != 0xffff) return fail(15, "pads");

    std::uint16_t port2 = 0;
    const int listen2 = am3d::net::lockstep_listen(&port2);
    if (listen2 < 0) return fail(16, "listen2");
    int mismatch_status = 0;
    std::thread host2([&] {
        const int fd = am3d::net::lockstep_accept(listen2);
        if (fd < 0) {
            mismatch_status = 17;
            return;
        }
        std::uint8_t remote_hash[32];
        if (am3d::net::lockstep_handshake(fd, local, remote_hash) != 1) mismatch_status = 18;
        am3d::net::lockstep_close(fd);
    });
    const int client2 = am3d::net::lockstep_connect("127.0.0.1", port2);
    if (client2 < 0) {
        host2.join();
        am3d::net::lockstep_close(listen2);
        return fail(19, "connect2");
    }
    std::uint8_t remote2[32];
    const int compared = am3d::net::lockstep_handshake(client2, other, remote2);
    am3d::net::lockstep_close(client2);
    host2.join();
    am3d::net::lockstep_close(listen2);
    if (mismatch_status != 0) return mismatch_status;
    if (compared != 1) return fail(20, "mismatch");
    std::printf("lockstep ok\n");
    return 0;
}
