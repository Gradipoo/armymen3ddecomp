// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace am3d::launcher {

struct Environment {
    std::vector<std::pair<std::string, std::string>> set;
    std::vector<std::string> unset;
};

// One child process. Standard output and error are joined and read line by
// line on a background thread. No console window opens on Windows.
class Process {
public:
    Process() = default;
    Process(const Process&) = delete;
    Process& operator=(const Process&) = delete;
    ~Process();

    // args[0] is found on PATH when it has no folder. Paths are UTF-8.
    bool start(const std::vector<std::string>& args, const Environment& env = {},
               const std::string& cwd = {});
    bool running() const { return running_.load(); }
    bool started() const { return started_; }
    int exit_code() const { return exit_code_.load(); }
    // Lines read since the last call.
    std::vector<std::string> take_lines();
    // Every line read so far.
    std::vector<std::string> all_lines();
    void wait();

private:
    void add_line(std::string line);

    std::thread reader_;
    std::mutex mutex_;
    std::vector<std::string> fresh_;
    std::vector<std::string> all_;
    std::atomic<bool> running_{false};
    std::atomic<int> exit_code_{-1};
    bool started_ = false;
};

// Runs a command to the end and returns its output lines. exit_code gets
// its status, or -1 when it could not start.
std::vector<std::string> run_and_capture(const std::vector<std::string>& args, int* exit_code);

}  // namespace am3d::launcher
