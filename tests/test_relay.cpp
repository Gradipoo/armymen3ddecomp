// SPDX-License-Identifier: GPL-3.0-or-later
// The internet relay: join links, tokens, pairing and pass-through, the
// delayed pad exchange, and, given the relay program's path, the program.
#include "lockstep.hpp"
#include "relay.hpp"
#include "relay_process.hpp"
#include "sockets.hpp"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <string>
#include <thread>
#include <vector>

using namespace am3d::net;

namespace {

int failures = 0;

void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++failures;
    }
}

void links() {
    const RelayLink link{"203.0.113.7", 47391, "ABCDEFGHJKLM"};
    check(format_link(link) == "am3d:203.0.113.7:47391:ABCDEFGHJKLM", "link text");
    const auto back = parse_link("  am3d:203.0.113.7:47391:abcdefghjklm\r\n");
    check(back && back->host == "203.0.113.7" && back->port == 47391 && back->token == "ABCDEFGHJKLM",
          "link read back with any case and spaces");
    check(parse_link("AM3D:10.0.0.2:1:ABCDEFGHJKLM").has_value(), "capital prefix");
    for (const char* bad : {"", "am3d:", "http://x", "am3d:203.0.113.7:47391", "am3d:203.0.113:47391:ABCDEFGHJKLM",
                            "am3d:203.0.113.7:0:ABCDEFGHJKLM", "am3d:203.0.113.7:70000:ABCDEFGHJKLM",
                            "am3d:203.0.113.7:47391:ABCDEFGHJKL", "am3d:203.0.113.7:47391:ABCDEFGHJKLO",
                            "am3d:203.0.113.7:47391:ABCDEFGHJKLM:X", "am3d:host.example:47391:ABCDEFGHJKLM"})
        check(!parse_link(bad).has_value(), bad);
    const std::string token = make_token();
    check(token.size() == kTokenLength, "token length");
    check(token.find_first_not_of(std::string(kTokenLetters)) == std::string::npos, "token letters");
    check(make_token() != token, "tokens differ");
    for (const char* inside : {"10.1.2.3", "192.168.1.1", "172.16.0.1", "172.31.255.255", "100.64.0.1",
                               "100.127.255.255", "127.0.0.1", "169.254.1.1", "0.0.0.0", "nonsense"})
        check(private_ipv4(inside), inside);
    for (const char* outside : {"8.8.8.8", "172.32.0.1", "100.128.0.1", "203.0.113.7", "192.169.0.1"})
        check(!private_ipv4(outside), outside);
}

// Two connected sockets on this computer.
bool socket_pair(int* a, int* b) {
    std::uint16_t port = 0;
    const int listener = sockets::listen_on(nullptr, &port);
    if (listener < 0) return false;
    *a = sockets::connect_to("127.0.0.1", port, 2000);
    *b = sockets::accept_from(listener);
    sockets::close_socket(listener);
    return *a >= 0 && *b >= 0;
}

void delayed_pads(unsigned delay) {
    int a = -1, b = -1;
    check(socket_pair(&a, &b), "socket pair");
    constexpr int kFrames = 200;
    std::vector<std::uint16_t> a_local, a_remote, b_local, b_remote;
    const auto play = [&](int fd, std::uint16_t base, std::vector<std::uint16_t>& local,
                          std::vector<std::uint16_t>& remote) {
        LockstepPads pads(fd, delay);
        for (int frame = 0; frame < kFrames; ++frame) {
            std::uint16_t mine = 0, theirs = 0;
            if (pads.exchange(std::uint16_t(base + frame), &mine, &theirs) != 0) return;
            local.push_back(mine);
            remote.push_back(theirs);
        }
    };
    std::thread other(play, b, std::uint16_t(0x2000), std::ref(b_local), std::ref(b_remote));
    play(a, 0x1000, a_local, a_remote);
    other.join();
    check(a_local.size() == kFrames && b_local.size() == kFrames, "every frame exchanged");
    check(a_local == b_remote && b_local == a_remote, "both computers apply the same pads");
    bool shifted = true;
    for (int frame = 0; frame < kFrames && frame < int(a_local.size()); ++frame) {
        const std::uint16_t want = frame < int(delay) ? kLockstepIdlePad : std::uint16_t(0x1000 + frame - int(delay));
        shifted = shifted && a_local[std::size_t(frame)] == want;
    }
    check(shifted, delay ? "pads apply delay frames later" : "no delay applies the pad at once");
    sockets::close_socket(a);
    sockets::close_socket(b);
}

void versions() {
    const auto word = lockstep_version(6, kLockstepInternetDelay, 200);
    check(lockstep_version_protocol(word) == 6 && lockstep_version_delay(word) == 4 &&
              lockstep_version_speed(word) == 200,
          "version word");
    check(lockstep_version(5, 0) == 5, "no delay at full speed keeps the old version word");
    check(lockstep_version(5, 0, 200) == (5u | 200u << 16), "speed where the session put it");
}

void relay_pairs() {
    std::uint16_t port = 0;
    const int listener = sockets::listen_on(nullptr, &port);
    check(listener >= 0, "relay listens");
    const std::string token = "ABCDEFGHJKLM";
    std::atomic<int> result{99};
    std::thread relay([&] { result = run_relay(listener, token, 5000); });
    const RelayLink link{"127.0.0.1", port, token};

    char reply = 0;
    const int host = relay_connect(link, RelayRole::host, "v1", 2000, &reply);
    check(host >= 0 && reply == kRelayWaiting, "host seated");
    RelayLink wrong = link;
    wrong.token = "MLKJHGFEDCBA";
    check(relay_connect(wrong, RelayRole::join, "v1", 2000, &reply) < 0 && reply == kRelayBadToken,
          "wrong token turned away");
    check(relay_connect(link, RelayRole::host, "v1", 2000, &reply) < 0 && reply == kRelayBusy, "second host turned away");
    std::string other;
    check(relay_connect(link, RelayRole::join, "v2", 2000, &reply, &other) < 0 && reply == kRelayOtherBuild &&
              other == "v1",
          "joiner on another build told the host's");
    check(relay_wait_paired(host, 100) == 0, "host still waits");
    const int join = relay_connect(link, RelayRole::join, "v1", 2000, &reply);
    check(join >= 0 && reply == kRelayWaiting, "joiner seated");
    check(relay_wait_paired(host, 2000) == 1 && relay_wait_paired(join, 2000) == 1, "both paired");
    const char ping[5] = "ping";
    char got[5] = {};
    check(sockets::send_all(host, ping, 4) == 0 && sockets::recv_all(join, got, 4) == 0 && std::string(got) == "ping",
          "host to joiner");
    check(sockets::send_all(join, "pong", 4) == 0 && sockets::recv_all(host, got, 4) == 0 && std::string(got) == "pong",
          "joiner to host");
    sockets::close_socket(join);
    relay.join();
    check(result == 0, "relay ends with the match");
    sockets::close_socket(host);
    sockets::close_socket(listener);

    const int lonely = sockets::listen_on(nullptr, &port);
    check(run_relay(lonely, token, 200) == 1, "relay ends when no host comes");
    sockets::close_socket(lonely);
}

void status_file() {
    const auto path = std::filesystem::temp_directory_path() / ("am3d-status-test-" + make_token() + ".txt");
    RelayStatus written;
    written.link = "am3d:203.0.113.7:47391:ABCDEFGH2345";
    written.home_link = "am3d:192.168.1.20:47391:ABCDEFGH2345";
    written.local_port = 47391;
    check(!read_relay_status(path).written, "no status before the relay writes it");
    check(write_relay_status(path, written), "status written");
    const auto read = read_relay_status(path);
    check(read.written && read.link == written.link && read.home_link == written.home_link &&
              read.local_port == 47391 && !read.lan_only && read.note.empty() && read.error.empty(),
          "status read back");
    std::filesystem::remove(path);
}

void relay_program(const std::filesystem::path& exe) {
    const auto folder = std::filesystem::temp_directory_path();
    const auto status_path = folder / ("am3d-relay-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".txt");
    RelayProcess process;
    check(process.start(exe, {"--status", status_path.string(), "--port", "0", "--address", "127.0.0.1",
                              "--host-wait", "10000"}),
          "relay program starts");
    RelayStatus status;
    // A slow test machine can take seconds to start a program.
    for (int i = 0; i < 400 && !status.written; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
        status = read_relay_status(status_path);
    }
    check(status.written && status.error.empty(), "relay program writes its status");
    const auto link = parse_link(status.link);
    check(link && link->host == "127.0.0.1", "relay program link");
    if (link) {
        char reply = 0;
        const int host = relay_connect(*link, RelayRole::host, "v1", 2000, &reply);
        const int join = relay_connect(*link, RelayRole::join, "v1", 2000, &reply);
        check(host >= 0 && join >= 0 && relay_wait_paired(host, 2000) == 1 && relay_wait_paired(join, 2000) == 1,
              "relay program pairs");
        // A lockstep handshake runs through it as over a direct connection.
        std::uint8_t hash[32] = {1, 2, 3}, remote_a[32], remote_b[32];
        std::uint32_t map_a = 2, map_b = kLockstepAnyMap;
        int result_b = -9;
        std::thread joiner([&] { result_b = lockstep_handshake_map(join, 5, &map_b, hash, remote_b); });
        const int result_a = lockstep_handshake_map(host, 5, &map_a, hash, remote_a);
        joiner.join();
        check(result_a == 0 && result_b == 0 && map_b == 2, "handshake through the relay");
        sockets::close_socket(host);
        sockets::close_socket(join);
    }
    for (int i = 0; i < 200 && process.running(); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
    check(!process.running(), "relay program ends after the match");
    std::filesystem::remove(status_path);

    RelayProcess waiting;
    check(waiting.start(exe, {"--status", status_path.string(), "--port", "0", "--address", "127.0.0.1"}),
          "second relay starts");
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    const auto start = std::chrono::steady_clock::now();
    waiting.stop();
    check(!waiting.running() && std::chrono::steady_clock::now() - start < std::chrono::seconds(4), "relay stops");
    std::filesystem::remove(status_path);
}

}  // namespace

int main(int argc, char** argv) {
    if (!sockets::startup()) return 1;
    if (argc > 1) {
        relay_program(argv[1]);
    } else {
        links();
        versions();
        status_file();
        delayed_pads(0);
        delayed_pads(kLockstepInternetDelay);
        relay_pairs();
    }
    if (failures) return 1;
    std::printf("test_relay: ok\n");
    return 0;
}
