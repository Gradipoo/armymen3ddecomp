// SPDX-License-Identifier: GPL-3.0-or-later
#include "process.hpp"

#include <cerrno>
#include <cstring>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
#endif

namespace am3d::launcher {
namespace {

// Splits a byte stream into lines. A trailing carriage return is dropped.
struct LineSplitter {
    std::string partial;
    template <typename Emit>
    void feed(const char* data, std::size_t size, Emit emit) {
        for (std::size_t i = 0; i < size; ++i) {
            if (data[i] == '\n') {
                if (!partial.empty() && partial.back() == '\r') partial.pop_back();
                emit(std::move(partial));
                partial.clear();
            } else {
                partial += data[i];
            }
        }
    }
    template <typename Emit>
    void finish(Emit emit) {
        if (!partial.empty()) emit(std::move(partial));
        partial.clear();
    }
};

#ifdef _WIN32
std::wstring widen(const std::string& text) {
    if (text.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), nullptr, 0);
    std::wstring out(std::size_t(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), out.data(), n);
    return out;
}

// The C runtime splits the command line again on the child's side.
std::wstring quote(const std::wstring& arg) {
    if (!arg.empty() && arg.find_first_of(L" \t\"") == std::wstring::npos) return arg;
    std::wstring out = L"\"";
    std::size_t slashes = 0;
    for (const wchar_t c : arg) {
        if (c == L'\\') {
            ++slashes;
            continue;
        }
        out.append(c == L'"' ? slashes * 2 + 1 : slashes, L'\\');
        slashes = 0;
        out += c;
    }
    out.append(slashes * 2, L'\\');
    return out + L'"';
}

std::wstring environment_block(const Environment& env) {
    std::vector<std::wstring> entries;
    if (wchar_t* block = GetEnvironmentStringsW()) {
        for (const wchar_t* p = block; *p; p += std::wcslen(p) + 1) entries.emplace_back(p);
        FreeEnvironmentStringsW(block);
    }
    const auto drop = [&](const std::wstring& name) {
        const std::wstring prefix = name + L"=";
        for (auto it = entries.begin(); it != entries.end();) {
            if (_wcsnicmp(it->c_str(), prefix.c_str(), prefix.size()) == 0) it = entries.erase(it);
            else ++it;
        }
    };
    for (const auto& name : env.unset) drop(widen(name));
    for (const auto& [name, value] : env.set) {
        drop(widen(name));
        entries.push_back(widen(name) + L"=" + widen(value));
    }
    std::wstring out;
    for (const auto& entry : entries) {
        out += entry;
        out += L'\0';
    }
    out += L'\0';
    return out;
}
#else
std::vector<std::string> environment_entries(const Environment& env) {
    std::vector<std::string> entries;
    for (char** p = environ; *p; ++p) entries.emplace_back(*p);
    const auto drop = [&](const std::string& name) {
        const std::string prefix = name + "=";
        for (auto it = entries.begin(); it != entries.end();) {
            if (it->compare(0, prefix.size(), prefix) == 0) it = entries.erase(it);
            else ++it;
        }
    };
    for (const auto& name : env.unset) drop(name);
    for (const auto& [name, value] : env.set) {
        drop(name);
        entries.push_back(name + "=" + value);
    }
    return entries;
}
#endif

}  // namespace

Process::~Process() {
    if (reader_.joinable()) reader_.join();
}

void Process::add_line(std::string line) {
    std::lock_guard<std::mutex> lock(mutex_);
    all_.push_back(line);
    fresh_.push_back(std::move(line));
}

std::vector<std::string> Process::take_lines() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::string> out;
    out.swap(fresh_);
    return out;
}

std::vector<std::string> Process::all_lines() {
    std::lock_guard<std::mutex> lock(mutex_);
    return all_;
}

void Process::wait() {
    if (reader_.joinable()) reader_.join();
}

bool Process::start(const std::vector<std::string>& args, const Environment& env, const std::string& cwd) {
    if (started_ || args.empty()) return false;
#ifdef _WIN32
    SECURITY_ATTRIBUTES inherit{sizeof inherit, nullptr, TRUE};
    HANDLE read_end = nullptr, write_end = nullptr;
    if (!CreatePipe(&read_end, &write_end, &inherit, 0)) return false;
    SetHandleInformation(read_end, HANDLE_FLAG_INHERIT, 0);
    HANDLE null_in = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &inherit,
                                 OPEN_EXISTING, 0, nullptr);
    STARTUPINFOW startup{};
    startup.cb = sizeof startup;
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = null_in;
    startup.hStdOutput = write_end;
    startup.hStdError = write_end;
    std::wstring command;
    for (const auto& arg : args) {
        if (!command.empty()) command += L' ';
        command += quote(widen(arg));
    }
    std::wstring block = environment_block(env);
    const std::wstring folder = widen(cwd);
    PROCESS_INFORMATION info{};
    const BOOL ok = CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE,
                                   CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT, block.data(),
                                   folder.empty() ? nullptr : folder.c_str(), &startup, &info);
    CloseHandle(write_end);
    if (null_in != INVALID_HANDLE_VALUE) CloseHandle(null_in);
    if (!ok) {
        CloseHandle(read_end);
        return false;
    }
    CloseHandle(info.hThread);
    started_ = true;
    running_ = true;
    reader_ = std::thread([this, read_end, process = info.hProcess] {
        LineSplitter lines;
        char buffer[4096];
        DWORD got = 0;
        while (ReadFile(read_end, buffer, sizeof buffer, &got, nullptr) && got > 0)
            lines.feed(buffer, got, [this](std::string line) { add_line(std::move(line)); });
        lines.finish([this](std::string line) { add_line(std::move(line)); });
        CloseHandle(read_end);
        WaitForSingleObject(process, INFINITE);
        DWORD code = 1;
        GetExitCodeProcess(process, &code);
        CloseHandle(process);
        exit_code_ = int(code);
        running_ = false;
    });
    return true;
#else
    int pipe_fds[2];
    if (pipe(pipe_fds) != 0) return false;
    fcntl(pipe_fds[0], F_SETFD, FD_CLOEXEC);
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_addopen(&actions, 0, "/dev/null", O_RDONLY, 0);
    posix_spawn_file_actions_adddup2(&actions, pipe_fds[1], 1);
    posix_spawn_file_actions_adddup2(&actions, pipe_fds[1], 2);
    posix_spawn_file_actions_addclose(&actions, pipe_fds[1]);
#if defined(__APPLE__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#endif
    // The _np name works from macOS 10.15 and glibc 2.29. Newer systems
    // also have the plain name, older ones do not.
    if (!cwd.empty()) posix_spawn_file_actions_addchdir_np(&actions, cwd.c_str());
#if defined(__APPLE__)
#pragma clang diagnostic pop
#endif
    std::vector<char*> argv;
    for (const auto& arg : args) argv.push_back(const_cast<char*>(arg.c_str()));
    argv.push_back(nullptr);
    std::vector<std::string> entries = environment_entries(env);
    std::vector<char*> envp;
    for (auto& entry : entries) envp.push_back(entry.data());
    envp.push_back(nullptr);
    pid_t pid = 0;
    const int spawned = posix_spawnp(&pid, argv[0], &actions, nullptr, argv.data(), envp.data());
    posix_spawn_file_actions_destroy(&actions);
    close(pipe_fds[1]);
    if (spawned != 0) {
        close(pipe_fds[0]);
        return false;
    }
    started_ = true;
    running_ = true;
    reader_ = std::thread([this, fd = pipe_fds[0], pid] {
        LineSplitter lines;
        char buffer[4096];
        ssize_t got = 0;
        while ((got = read(fd, buffer, sizeof buffer)) > 0 || (got < 0 && errno == EINTR))
            if (got > 0) lines.feed(buffer, std::size_t(got), [this](std::string line) { add_line(std::move(line)); });
        lines.finish([this](std::string line) { add_line(std::move(line)); });
        close(fd);
        int status = 0;
        while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {
        }
        exit_code_ = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + (WIFSIGNALED(status) ? WTERMSIG(status) : 0);
        running_ = false;
    });
    return true;
#endif
}

std::vector<std::string> run_and_capture(const std::vector<std::string>& args, int* exit_code) {
    Process process;
    if (!process.start(args)) {
        if (exit_code) *exit_code = -1;
        return {};
    }
    process.wait();
    if (exit_code) *exit_code = process.exit_code();
    return process.all_lines();
}

}  // namespace am3d::launcher
