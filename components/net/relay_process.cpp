// SPDX-License-Identifier: GPL-3.0-or-later
#include "relay_process.hpp"

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <system_error>
#include <thread>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <csignal>
#include <spawn.h>
#include <sys/types.h>
#include <sys/wait.h>
extern char** environ;
#endif

namespace am3d::net {

#ifdef _WIN32
namespace {

// The event RelayProcess::stop sets for the relay with this process id.
// Both sides create it, so neither has to come first.
HANDLE stop_event(DWORD pid) {
    const std::wstring name = L"Local\\am3d-relay-stop-" + std::to_wstring(pid);
    return CreateEventW(nullptr, TRUE, FALSE, name.c_str());
}

std::wstring wide(const std::string& text) {
    if (text.empty()) return {};
    const int size = MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), nullptr, 0);
    std::wstring out(std::size_t(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), out.data(), size);
    return out;
}

// Quotes one argument the way CommandLineToArgvW reads it back.
std::wstring quoted(const std::wstring& arg) {
    if (!arg.empty() && arg.find_first_of(L" \t\"") == std::wstring::npos) return arg;
    std::wstring out = L"\"";
    std::size_t slashes = 0;
    for (const wchar_t c : arg) {
        if (c == L'\\') {
            ++slashes;
        } else if (c == L'"') {
            out.append(slashes * 2 + 1, L'\\');
            slashes = 0;
        } else {
            slashes = 0;
        }
        out += c;
    }
    out.append(slashes, L'\\');
    return out + L"\"";
}

}  // namespace

bool RelayProcess::start(const std::filesystem::path& exe, const std::vector<std::string>& args) {
    if (process_) return false;
    std::wstring command = quoted(exe.wstring());
    for (const auto& arg : args) command += L" " + quoted(wide(arg));
    STARTUPINFOW startup{};
    startup.cb = sizeof startup;
    PROCESS_INFORMATION info{};
    if (!CreateProcessW(exe.wstring().c_str(), command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                        nullptr, nullptr, &startup, &info))
        return false;
    CloseHandle(info.hThread);
    process_ = info.hProcess;
    return true;
}

bool RelayProcess::running() {
    return process_ && WaitForSingleObject(static_cast<HANDLE>(process_), 0) == WAIT_TIMEOUT;
}

void watch_for_stop(std::atomic<bool>* stop) {
    HANDLE event = stop_event(GetCurrentProcessId());
    if (!event) return;
    std::thread([event, stop] {
        if (WaitForSingleObject(event, INFINITE) == WAIT_OBJECT_0) stop->store(true);
        CloseHandle(event);
    }).detach();
}

void RelayProcess::stop(int wait_ms) {
    if (!process_) return;
    const auto process = static_cast<HANDLE>(process_);
    if (HANDLE event = stop_event(GetProcessId(process))) {
        SetEvent(event);
        CloseHandle(event);
    }
    if (WaitForSingleObject(process, DWORD(wait_ms)) == WAIT_TIMEOUT) TerminateProcess(process, 1);
    CloseHandle(static_cast<HANDLE>(process_));
    process_ = nullptr;
}

#else

bool RelayProcess::start(const std::filesystem::path& exe, const std::vector<std::string>& args) {
    if (pid_ > 0) return false;
    std::vector<std::string> all{exe.string()};
    all.insert(all.end(), args.begin(), args.end());
    std::vector<char*> argv;
    for (auto& arg : all) argv.push_back(arg.data());
    argv.push_back(nullptr);
    pid_t pid = -1;
    if (posix_spawn(&pid, all[0].c_str(), nullptr, nullptr, argv.data(), environ) != 0) return false;
    pid_ = int(pid);
    return true;
}

bool RelayProcess::running() {
    if (pid_ <= 0) return false;
    int status = 0;
    if (waitpid(pid_, &status, WNOHANG) == 0) return true;
    pid_ = -1;
    return false;
}

void watch_for_stop(std::atomic<bool>*) {}

void RelayProcess::stop(int wait_ms) {
    if (pid_ <= 0) return;
    // SIGTERM lets the relay remove its router port before it ends.
    kill(pid_, SIGTERM);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(wait_ms);
    while (running() && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    if (pid_ > 0) {
        kill(pid_, SIGKILL);
        waitpid(pid_, nullptr, 0);
        pid_ = -1;
    }
}

#endif

RelayProcess::~RelayProcess() {
    stop();
}

RelayStatus read_relay_status(const std::filesystem::path& path) {
    RelayStatus status;
    std::ifstream in(path, std::ios::binary);
    if (!in) return status;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const auto space = line.find(' ');
        const std::string key = line.substr(0, space);
        const std::string value = space == std::string::npos ? std::string() : line.substr(space + 1);
        if (key == "link") status.link = value;
        else if (key == "local") status.local_port = unsigned(std::strtoul(value.c_str(), nullptr, 10));
        else if (key == "lan") status.lan_only = value == "1";
        else if (key == "home") status.home_link = value;
        else if (key == "note") status.note = value;
        else if (key == "error") status.error = value;
        else if (key == "end") status.written = true;
    }
    return status;
}

bool write_relay_status(const std::filesystem::path& path, const RelayStatus& status) {
    std::ostringstream out;
    if (!status.link.empty()) out << "link " << status.link << '\n';
    if (status.local_port) out << "local " << status.local_port << '\n';
    if (!status.home_link.empty()) out << "home " << status.home_link << '\n';
    if (status.lan_only) out << "lan 1\n";
    if (!status.note.empty()) out << "note " << status.note << '\n';
    if (!status.error.empty()) out << "error " << status.error << '\n';
    out << "end\n";
    const auto temporary = std::filesystem::path(path.string() + ".part");
    {
        std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
        file << out.str();
        if (!file) return false;
    }
    std::error_code error;
    std::filesystem::rename(temporary, path, error);
    return !error;
}

}  // namespace am3d::net
