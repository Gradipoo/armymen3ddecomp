// SPDX-License-Identifier: GPL-3.0-or-later
// Disc-free check of the files the online handshake hashes. The folder
// and bytes are synthetic.
#include "gameplay_inputs.hpp"
#include "resolver.h"

#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using am3d::recomp::gameplay_hash;
using am3d::recomp::gameplay_inputs;

namespace {

int failures = 0;

void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

void write(const fs::path& path, const std::string& bytes) {
    fs::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << bytes;
}

}  // namespace

int main() {
    const fs::path root = fs::temp_directory_path() / "am3d_gameplay_inputs";
    fs::remove_all(root);
    const fs::path disc = root / "disc";
    const fs::path mods = root / "mods";
    write(disc / "DATA" / "MUL2.TXT", "map two");
    write(disc / "DATA" / "ALP1.AI", "alpine");
    write(disc / "DATA" / ".DS_Store", "desktop");
    write(disc / "MOVIES" / "INTRO.STR", "movie");
    write(disc / "MISSION.INI", "2Player_ID = mul");
    write(disc / "SLUS_004.91", "PS-X EXE");

    // 1. DATA, MISSION.INI and the executable, in byte order. Movies and
    //    names starting with '.' are not inputs.
    const std::vector<std::string> expected = {"DATA/ALP1.AI", "DATA/MUL2.TXT", "MISSION.INI",
                                               "SLUS_004.91"};
    check(gameplay_inputs(disc, "SLUS_004.91") == expected, "input list");

    // 2. The hash is resolver_hash over that list.
    const char* names[] = {"DATA/ALP1.AI", "DATA/MUL2.TXT", "MISSION.INI", "SLUS_004.91"};
    char direct[65];
    check(resolver_hash("", disc.string().c_str(), names, 4, direct) == 0, "direct hash");
    const std::string plain = gameplay_hash("", disc, "SLUS_004.91");
    check(plain == direct, "same as resolver_hash");

    // 3. A mod of any listed file changes it. A movie or a dot file does not.
    write(disc / "MOVIES" / "INTRO.STR", "another movie");
    write(disc / "DATA" / ".DS_Store", "another desktop");
    check(gameplay_hash("", disc, "SLUS_004.91") == plain, "movie and dot file ignored");
    write(mods / "DATA" / "ALP1.AI", "modded alpine");
    const std::string modded = gameplay_hash(mods.string(), disc, "SLUS_004.91");
    check(!modded.empty() && modded != plain, "a mod changes the hash");
    check(gameplay_hash(mods.string(), disc, "SLUS_004.91") == modded, "same mod, same hash");

    // 4. A file only the mod has is an input, under DATA or beside
    //    MISSION.INI, so a peer without it cannot join.
    write(mods / "DATA" / "NEW8.MAP", "new map");
    write(mods / "EXTRA.INI", "extra");
    const std::vector<std::string> with_new = {"DATA/ALP1.AI", "DATA/MUL2.TXT", "DATA/NEW8.MAP", "EXTRA.INI",
                                               "MISSION.INI", "SLUS_004.91"};
    check(gameplay_inputs(disc, "SLUS_004.91", mods) == with_new, "new mod files listed");
    const std::string added = gameplay_hash(mods.string(), disc, "SLUS_004.91");
    check(!added.empty() && added != modded, "a new file changes the hash");
    write(mods / "DATA" / "NEW8.MAP", "another new map");
    check(gameplay_hash(mods.string(), disc, "SLUS_004.91") != added, "its bytes count");

    // 5. A missing executable fails.
    check(gameplay_hash("", disc, "MISSING.EXE").empty(), "missing executable");

    fs::remove_all(root);
    if (failures == 0) std::printf("gameplay_inputs: ok\n");
    return failures == 0 ? 0 : 1;
}
