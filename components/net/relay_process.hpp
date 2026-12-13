// SPDX-License-Identifier: GPL-3.0-or-later
// The host's game starts the relay (src/relay/main.cpp) as its own program
// and reads what it found from a small status file.
#pragma once

#include <atomic>
#include <filesystem>
#include <string>
#include <vector>

namespace am3d::net {

// Called by the relay itself. Sets *stop when RelayProcess::stop asks.
// POSIX sends SIGTERM, which the relay handles itself, so this does
// nothing there. Windows has no such signal for a program without a
// console, so stop sets a named event the relay watches.
void watch_for_stop(std::atomic<bool>* stop);

class RelayProcess {
public:
    RelayProcess() = default;
    RelayProcess(const RelayProcess&) = delete;
    RelayProcess& operator=(const RelayProcess&) = delete;
    // Waits a few seconds for the relay to finish, then ends it.
    ~RelayProcess();

    // Paths and arguments are UTF-8. No console window opens on Windows.
    bool start(const std::filesystem::path& exe, const std::vector<std::string>& args);
    bool running();
    // Asks the relay to stop, so it can close its router port, and waits up
    // to wait_ms before ending it.
    void stop(int wait_ms = 3000);

private:
#ifdef _WIN32
    void* process_ = nullptr;
#else
    int pid_ = -1;
#endif
};

// The status file the relay writes once, all at once. A line per fact:
//   link am3d:<IPv4>:<port>:<token>
//   local <port>          the relay's port on this computer, for the host's game
//   home am3d:...         the link for a player on the host's own network
//   lan 1                 only players on the host's network can join
//   note <text>           why, in capitals for the wait screen
//   error <text>          the relay could not start
struct RelayStatus {
    bool written = false;
    std::string link;
    unsigned local_port = 0;
    std::string home_link;
    bool lan_only = false;
    std::string note;
    std::string error;
};
RelayStatus read_relay_status(const std::filesystem::path& path);
// Writes the file under another name, then renames it, so a reader never
// sees half of it.
bool write_relay_status(const std::filesystem::path& path, const RelayStatus& status);

}  // namespace am3d::net
