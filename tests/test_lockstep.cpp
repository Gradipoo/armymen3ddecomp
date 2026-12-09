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
        if (am3d::net::lockstep_handshake(fd, am3d::net::kLockstepVersion, 0u, local, remote) != 0) {
            host_status = 9;
        }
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
    if (am3d::net::lockstep_handshake(client, am3d::net::kLockstepVersion, 0u, local, remote) != 0) {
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
        if (am3d::net::lockstep_handshake(fd, am3d::net::kLockstepVersion, 0u, local, remote_hash) != 1) {
            mismatch_status = 18;
        }
        am3d::net::lockstep_close(fd);
    });
    const int client2 = am3d::net::lockstep_connect("127.0.0.1", port2);
    if (client2 < 0) {
        host2.join();
        am3d::net::lockstep_close(listen2);
        return fail(19, "connect2");
    }
    std::uint8_t remote2[32];
    const int compared =
        am3d::net::lockstep_handshake(client2, am3d::net::kLockstepVersion, 0u, other, remote2);
    am3d::net::lockstep_close(client2);
    host2.join();
    am3d::net::lockstep_close(listen2);
    if (mismatch_status != 0) return mismatch_status;
    if (compared != 1) return fail(20, "mismatch");

    std::uint16_t port3 = 0;
    const int listen3 = am3d::net::lockstep_listen(&port3, "127.0.0.1");
    if (listen3 < 0) return fail(21, "listen3");
    int version_status = 0;
    std::thread host3([&] {
        const int fd = am3d::net::lockstep_accept(listen3);
        if (fd < 0) {
            version_status = 22;
            return;
        }
        std::uint8_t remote_hash[32];
        if (am3d::net::lockstep_handshake(fd, am3d::net::kLockstepVersion, 0u, local, remote_hash) !=
            2) {
            version_status = 23;
        }
        am3d::net::lockstep_close(fd);
    });
    const int client3 = am3d::net::lockstep_connect("127.0.0.1", port3);
    if (client3 < 0) {
        host3.join();
        am3d::net::lockstep_close(listen3);
        return fail(24, "connect3");
    }
    std::uint8_t remote3[32];
    const int version_cmp =
        am3d::net::lockstep_handshake(client3, am3d::net::kLockstepVersion + 1u, 0u, local, remote3);
    am3d::net::lockstep_close(client3);
    host3.join();
    am3d::net::lockstep_close(listen3);
    if (version_status != 0) return version_status;
    if (version_cmp != 2) return fail(25, "version");

    std::uint16_t port4 = 0;
    const int listen4 = am3d::net::lockstep_listen(&port4);
    if (listen4 < 0) return fail(26, "listen4");
    int map_status = 0;
    std::thread host4([&] {
        const int fd = am3d::net::lockstep_accept(listen4);
        if (fd < 0) {
            map_status = 27;
            return;
        }
        std::uint8_t remote_hash[32];
        if (am3d::net::lockstep_handshake(fd, am3d::net::kLockstepVersion, 0u, local, remote_hash) !=
            3) {
            map_status = 28;
        }
        am3d::net::lockstep_close(fd);
    });
    const int client4 = am3d::net::lockstep_connect("127.0.0.1", port4);
    if (client4 < 0) {
        host4.join();
        am3d::net::lockstep_close(listen4);
        return fail(29, "connect4");
    }
    std::uint8_t remote4[32];
    const int map_cmp =
        am3d::net::lockstep_handshake(client4, am3d::net::kLockstepVersion, 1u, local, remote4);
    am3d::net::lockstep_close(client4);
    host4.join();
    am3d::net::lockstep_close(listen4);
    if (map_status != 0) return map_status;
    if (map_cmp != 3) return fail(30, "map");

    std::uint16_t port5 = 0;
    const int listen5 = am3d::net::lockstep_listen(&port5);
    if (listen5 < 0) return fail(31, "listen5");
    int drop_status = 0;
    std::thread host5([&] {
        const int fd = am3d::net::lockstep_accept(listen5);
        if (fd < 0) {
            drop_status = 32;
            return;
        }
        std::uint8_t remote_hash[32];
        if (am3d::net::lockstep_handshake(fd, am3d::net::kLockstepVersion, 0u, local, remote_hash) !=
            0) {
            drop_status = 33;
        }
        am3d::net::lockstep_close(fd);
    });
    const int client5 = am3d::net::lockstep_connect("127.0.0.1", port5);
    if (client5 < 0) {
        host5.join();
        am3d::net::lockstep_close(listen5);
        return fail(34, "connect5");
    }
    std::uint8_t remote5[32];
    if (am3d::net::lockstep_handshake(client5, am3d::net::kLockstepVersion, 0u, local, remote5) !=
        0) {
        host5.join();
        am3d::net::lockstep_close(client5);
        am3d::net::lockstep_close(listen5);
        return fail(35, "handshake5");
    }
    host5.join();
    std::uint16_t d1 = 0;
    std::uint16_t d2 = 0;
    if (am3d::net::lockstep_exchange(client5, 0xffff, 0xffff, &d1, &d2) != -1) {
        am3d::net::lockstep_close(client5);
        am3d::net::lockstep_close(listen5);
        return fail(36, "disconnect");
    }
    am3d::net::lockstep_close(client5);
    am3d::net::lockstep_close(listen5);
    if (drop_status != 0) return drop_status;

    // The waiting forms: no peer yet, then a peer, then a closed port.
    std::uint16_t port6 = 0;
    const int listen6 = am3d::net::lockstep_listen(&port6);
    if (listen6 < 0) return fail(37, "listen6");
    if (am3d::net::lockstep_accept_wait(listen6, 20) != -2) return fail(38, "accept timeout");
    const int client6 = am3d::net::lockstep_connect_wait("127.0.0.1", port6, 1000);
    const int host6 = am3d::net::lockstep_accept_wait(listen6, 1000);
    if (client6 < 0 || host6 < 0) return fail(39, "connect wait");
    std::uint16_t e1 = 0, e2 = 0;
    std::thread host6_side([&] { am3d::net::lockstep_exchange(host6, 0x1234, 0xffff, &e1, &e2); });
    std::uint16_t f1 = 0, f2 = 0;
    const int exchanged = am3d::net::lockstep_exchange(client6, 0xffff, 0xffff, &f1, &f2);
    host6_side.join();
    am3d::net::lockstep_close(client6);
    am3d::net::lockstep_close(host6);
    am3d::net::lockstep_close(listen6);
    if (exchanged != 0 || f1 != 0x1234) return fail(40, "blocking after connect wait");
    if (am3d::net::lockstep_connect_wait("127.0.0.1", port6, 300) >= 0) return fail(41, "closed port");

    // Join sends kLockstepAnyMap and takes the host's map. Two such peers
    // have no map to play.
    const auto pair_maps = [&](std::uint32_t host_map, std::uint32_t join_map, int* host_result,
                               int* join_result) {
        std::uint16_t port = 0;
        const int listen = am3d::net::lockstep_listen(&port);
        if (listen < 0) return false;
        std::thread host([&] {
            const int fd = am3d::net::lockstep_accept(listen);
            std::uint8_t remote_hash[32];
            *host_result = am3d::net::lockstep_handshake_map(fd, am3d::net::kLockstepVersion,
                                                             &host_map, local, remote_hash);
            am3d::net::lockstep_close(fd);
        });
        const int client = am3d::net::lockstep_connect("127.0.0.1", port);
        std::uint8_t remote_hash[32];
        *join_result = am3d::net::lockstep_handshake_map(client, am3d::net::kLockstepVersion,
                                                         &join_map, local, remote_hash);
        host.join();
        am3d::net::lockstep_close(client);
        am3d::net::lockstep_close(listen);
        return host_map == 3u && join_map == 3u;
    };
    int host_result = -1, join_result = -1;
    if (!pair_maps(3u, am3d::net::kLockstepAnyMap, &host_result, &join_result) ||
        host_result != 0 || join_result != 0) {
        return fail(42, "join takes the host map");
    }
    pair_maps(am3d::net::kLockstepAnyMap, am3d::net::kLockstepAnyMap, &host_result, &join_result);
    if (host_result != 3 || join_result != 3) return fail(43, "two joins");

    std::printf("lockstep ok\n");
    return 0;
}
