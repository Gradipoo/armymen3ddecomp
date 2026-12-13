// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <filesystem>
#include <string>

namespace am3d::relay {

// Windows: makes sure Windows Defender Firewall lets this relay program take
// incoming TCP connections. When its rule is missing, Windows asks the
// player once for administrator approval (UAC) to add it. Without the rule,
// joins from outside the network are dropped. Returns a line for the log.
// Elsewhere: does nothing and returns an empty line.
std::string ensure_firewall_rule(const std::filesystem::path& program);

#ifdef _WIN32
std::wstring firewall_rule_name(const std::filesystem::path& program);
#endif

}  // namespace am3d::relay
