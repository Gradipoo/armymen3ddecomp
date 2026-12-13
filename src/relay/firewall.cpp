// SPDX-License-Identifier: GPL-3.0-or-later
#include "firewall.hpp"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>

#include <cwctype>
#include <cstdint>
#include <cstdio>
#endif

namespace am3d::relay {

#ifdef _WIN32
namespace {

// netsh, hidden, to the end. Its exit code, or -1.
int run_hidden(const std::wstring& arguments) {
    std::wstring command = L"netsh.exe " + arguments;
    STARTUPINFOW startup{};
    startup.cb = sizeof startup;
    PROCESS_INFORMATION info{};
    if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr,
                        &startup, &info))
        return -1;
    WaitForSingleObject(info.hProcess, 15000);
    DWORD code = DWORD(-1);
    GetExitCodeProcess(info.hProcess, &code);
    CloseHandle(info.hThread);
    CloseHandle(info.hProcess);
    return int(code);
}

}  // namespace

std::wstring firewall_rule_name(const std::filesystem::path& program) {
    // One rule per copy of the relay: the name carries a hash of its path,
    // so a moved or newer release gets its own rule.
    std::uint32_t hash = 2166136261u;
    for (const wchar_t c : program.wstring()) {
        hash ^= std::uint32_t(std::towlower(c));
        hash *= 16777619u;
    }
    wchar_t suffix[16];
    std::swprintf(suffix, 16, L"%08x", hash);
    return L"Army Men 3D relay " + std::wstring(suffix);
}

std::string ensure_firewall_rule(const std::filesystem::path& program) {
    const std::wstring name = firewall_rule_name(program);
    // "show rule" exits with 0 when a rule of that name exists.
    if (run_hidden(L"advfirewall firewall show rule name=\"" + name + L"\"") == 0)
        return "firewall: rule present";
    // Adding a rule needs an administrator, so Windows asks once (UAC).
    const std::wstring parameters = L"advfirewall firewall add rule name=\"" + name +
                                    L"\" dir=in action=allow protocol=TCP enable=yes profile=any program=\"" +
                                    program.wstring() + L"\"";
    SHELLEXECUTEINFOW execute{};
    execute.cbSize = sizeof execute;
    execute.fMask = SEE_MASK_NOCLOSEPROCESS;
    execute.lpVerb = L"runas";
    execute.lpFile = L"netsh.exe";
    execute.lpParameters = parameters.c_str();
    execute.nShow = SW_HIDE;
    if (!ShellExecuteExW(&execute)) {
        return GetLastError() == ERROR_CANCELLED ? "firewall: the player declined the rule"
                                                 : "firewall: could not ask for the rule";
    }
    DWORD code = DWORD(-1);
    if (execute.hProcess) {
        WaitForSingleObject(execute.hProcess, 60000);
        GetExitCodeProcess(execute.hProcess, &code);
        CloseHandle(execute.hProcess);
    }
    return code == 0 ? "firewall: rule added" : "firewall: netsh failed";
}

#else

std::string ensure_firewall_rule(const std::filesystem::path&) {
    return {};
}

#endif

}  // namespace am3d::relay
