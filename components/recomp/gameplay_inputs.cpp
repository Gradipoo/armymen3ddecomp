// SPDX-License-Identifier: GPL-3.0-or-later
#include "gameplay_inputs.hpp"

#include "resolver.h"

#include <algorithm>
#include <system_error>

namespace am3d::recomp {

std::vector<std::string> gameplay_inputs(const std::filesystem::path& disc_dir,
                                         const std::string& exe_name,
                                         const std::filesystem::path& mods_dir) {
    std::vector<std::string> names = {"MISSION.INI", exe_name};
    std::error_code error;
    const auto add_files = [&](const std::filesystem::path& folder, const std::string& prefix) {
        if (folder.empty()) return;
        for (const auto& entry : std::filesystem::directory_iterator(folder, error)) {
            if (!entry.is_regular_file(error)) continue;
            const std::string name = entry.path().filename().string();
            if (name.empty() || name[0] == '.') continue;
            names.push_back(prefix + name);
        }
        error.clear();
    };
    add_files(disc_dir / "DATA", "DATA/");
    if (!mods_dir.empty()) {
        add_files(mods_dir / "DATA", "DATA/");
        add_files(mods_dir, "");
    }
    std::sort(names.begin(), names.end());
    names.erase(std::unique(names.begin(), names.end()), names.end());
    return names;
}

std::string gameplay_hash(const std::string& mods_dir, const std::filesystem::path& disc_dir,
                          const std::string& exe_name) {
    const auto names = gameplay_inputs(disc_dir, exe_name, mods_dir.empty() ? std::filesystem::path() : std::filesystem::path(mods_dir));
    std::vector<const char*> paths;
    for (const auto& name : names) paths.push_back(name.c_str());
    char hex[65];
    const std::string disc = disc_dir.string();
    if (resolver_hash(mods_dir.c_str(), disc.c_str(), paths.data(), paths.size(), hex) != 0) return {};
    return hex;
}

}  // namespace am3d::recomp
