// SPDX-License-Identifier: GPL-3.0-or-later
#include "cd_track.hpp"
#include "toy_kit.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

namespace am3d::recomp::detail {
namespace {

constexpr uint32_t raw_sector_size = 2352;
constexpr uint32_t mode2_data_offset = 24;
constexpr uint32_t user_sector_size = 2048;
std::ifstream track;
uint32_t track_first;
uint32_t track_count;
std::vector<uint32_t> track_positions;
std::filesystem::path mods_root{"mods"};

// The ISO 9660 tree as the disc has it.
struct IsoFile {
  uint32_t lba;
  uint32_t size;
  std::string path;
};

struct IsoDirectory {
  std::string path;    // "" is the root
  std::string parent;  // the root has none
  uint32_t lba;
  uint32_t size;
};

std::vector<IsoFile> iso_files;
std::vector<IsoDirectory> iso_directories;
uint32_t volume_sectors = 0;

// Mods. See docs/research/re/mod-files.md. A mod file replaces the disc
// file with its path, or adds one. The game finds files through the
// disc's directories (FUN_8005c514), so the host serves changed copies of
// them that give each mod file its size and place.
struct ModFile {
  std::string path;
  std::filesystem::path source;
  uint32_t lba = 0;
  uint32_t size = 0;
  std::vector<uint8_t> bytes;
  bool loaded = false;
};

struct ServedDirectory {
  uint32_t lba;
  std::vector<uint8_t> bytes;
};

std::vector<ModFile> mod_files;
std::vector<ToyPack> toy_packs;
// The sectors past the disc that hold moved and new files, from the first
// to one past the last. 0 and 0 when nothing moved.
uint32_t past_first = 0;
uint32_t past_end = 0;
// A read may run on this far past the last of them.
constexpr uint32_t past_read_on = 75u;
std::vector<ServedDirectory> served_directories;
// A CD position stops at 99:59:74.
constexpr uint32_t last_position = 100u * 60u * 75u;

struct AudioFile {
  std::filesystem::path path;
  uint32_t first;    // Setloc position of the file's first sector
  uint32_t sectors;
  bool audio;
};

std::vector<AudioFile> audio_files;
std::ifstream audio_stream;
size_t audio_open = SIZE_MAX;

uint32_t load_le32(const uint8_t *bytes) {
  return uint32_t(bytes[0]) | uint32_t(bytes[1]) << 8u | uint32_t(bytes[2]) << 16u |
         uint32_t(bytes[3]) << 24u;
}

uint8_t to_bcd(uint32_t decimal) {
  return uint8_t((decimal / 10u) * 16u + decimal % 10u);
}

bool read_sector(std::ifstream &stream, uint64_t lba, CdSector &sector) {
  const auto offset = static_cast<std::streamoff>(lba * raw_sector_size + mode2_data_offset);
  stream.clear();
  stream.seekg(offset);
  return bool(stream.read(reinterpret_cast<char *>(sector.data()),
                          static_cast<std::streamsize>(sector.size())));
}

void walk_directory(uint32_t lba, uint32_t size, const std::string &prefix, int depth) {
  if (depth > 8 || size == 0) return;
  const uint32_t sectors = (size + user_sector_size - 1u) / user_sector_size;
  for (uint32_t index = 0; index < sectors; ++index) {
    CdSector sector{};
    if (!read_sector(track, uint64_t(track_first) + lba + index, sector)) return;
    size_t offset = 0;
    while (offset < user_sector_size) {
      const uint8_t rec_len = sector[offset];
      if (rec_len == 0) break;
      if (offset + rec_len > user_sector_size) break;
      const uint8_t name_len = sector[offset + 32];
      if (rec_len < 34u || offset + 33u + name_len > offset + rec_len) {
        offset += rec_len;
        continue;
      }
      const uint8_t flags = sector[offset + 25];
      const uint8_t first = sector[offset + 33];
      if (name_len == 1 && (first == 0 || first == 1)) {
        offset += rec_len;
        continue;
      }
      std::string name(reinterpret_cast<const char *>(sector.data() + offset + 33), name_len);
      const auto semi = name.find(';');
      if (semi != std::string::npos) name.resize(semi);
      const uint32_t file_lba = load_le32(sector.data() + offset + 2);
      const uint32_t file_size = load_le32(sector.data() + offset + 10);
      const std::string rel = prefix.empty() ? name : prefix + "/" + name;
      if ((flags & 2u) != 0u) {
        iso_directories.push_back({rel, prefix, file_lba, file_size});
        walk_directory(file_lba, file_size, rel, depth + 1);
      } else {
        iso_files.push_back({file_lba, file_size, rel});
      }
      offset += rec_len;
    }
  }
}

void index_iso() {
  iso_files.clear();
  iso_directories.clear();
  CdSector descriptor{};
  if (!read_sector(track, uint64_t(track_first) + 16, descriptor)) return;
  volume_sectors = load_le32(descriptor.data() + 80);
  const uint32_t root_lba = load_le32(descriptor.data() + 158);
  const uint32_t root_size = load_le32(descriptor.data() + 166);
  iso_directories.push_back({"", "", root_lba, root_size});
  walk_directory(root_lba, root_size, "", 0);
}

uint32_t sectors_of(uint32_t size) {
  return (size + user_sector_size - 1u) / user_sector_size;
}

// ISO 9660 keeps a word both little and big endian.
void put_both(uint8_t *bytes, uint32_t value) {
  for (int i = 0; i < 4; ++i) {
    bytes[i] = uint8_t(value >> (8 * i));
    bytes[7 - i] = uint8_t(value >> (8 * i));
  }
}

std::vector<uint8_t> disc_bytes(uint32_t lba, uint32_t size) {
  std::vector<uint8_t> bytes(size_t(sectors_of(size)) * user_sector_size, 0);
  for (uint32_t i = 0; i < sectors_of(size); ++i) {
    CdSector sector{};
    if (read_sector(track, uint64_t(track_first) + lba + i, sector))
      std::memcpy(bytes.data() + size_t(i) * user_sector_size, sector.data(), user_sector_size);
  }
  return bytes;
}

// The offset of the record named name (without ";1") in a directory, or
// SIZE_MAX. Records never cross a sector.
size_t find_record(const std::vector<uint8_t> &directory, const std::string &name) {
  for (size_t sector = 0; sector < directory.size(); sector += user_sector_size) {
    for (size_t offset = 0; offset < user_sector_size;) {
      const uint8_t *record = directory.data() + sector + offset;
      if (record[0] < 34u || offset + record[0] > user_sector_size) break;
      std::string id(reinterpret_cast<const char *>(record + 33), record[32]);
      if (const auto semi = id.find(';'); semi != std::string::npos) id.resize(semi);
      if (id == name) return sector + offset;
      offset += record[0];
    }
  }
  return SIZE_MAX;
}

// The used bytes of a directory sector.
size_t sector_used(const uint8_t *sector) {
  size_t offset = 0;
  while (offset < user_sector_size && sector[offset] >= 34u && offset + sector[offset] <= user_sector_size)
    offset += sector[offset];
  return offset;
}

// An 8.3 name in upper case, as the disc and FUN_8005c254 have them.
bool iso_name(const std::string &name) {
  const auto dot = name.find('.');
  const std::string base = name.substr(0, dot);
  const std::string extension = dot == std::string::npos ? "" : name.substr(dot + 1);
  const auto good = [](const std::string &part, size_t most) {
    if (part.size() > most) return false;
    return std::all_of(part.begin(), part.end(), [](char c) {
      return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
    });
  };
  return !base.empty() && good(base, 8) && good(extension, 3) && name.find('.', dot + 1) == std::string::npos;
}

// Toy packs, see docs/research/re/toy-kit.md. Each DATA/<NAME>.TOY is
// read here and not served. Every multiplayer level (DATA/MUL*.GLB and
// .TMS, the mod's own copy when it gives one) is replaced by a merged
// copy that holds the packs' models and textures.
template <class Given>
void merge_toy_packs(std::vector<Given> &given) {
  toy_packs.clear();
  const auto upper = [](std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) { return char(std::toupper(ch)); });
    return text;
  };
  const auto read_file = [](const std::filesystem::path &source) {
    std::ifstream in(source, std::ios::binary);
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
  };
  for (auto it = given.begin(); it != given.end();) {
    const std::string path = upper(it->path);
    if (path.rfind("DATA/", 0) == 0 && path.size() > 9 && path.compare(path.size() - 4, 4, ".TOY") == 0) {
      ToyPack pack;
      const std::string stem = path.substr(5, path.size() - 9);
      if (parse_toy_pack(read_file(it->source), stem, pack))
        toy_packs.push_back(std::move(pack));
      else
        std::fprintf(stderr, "mods: skipped %s, not a toy pack\n", it->path.c_str());
      it = given.erase(it);
    } else {
      ++it;
    }
  }
  if (toy_packs.empty()) return;
  assign_toy_slots(toy_packs);
  for (const auto &pack : toy_packs) {
    size_t placed = 0;
    for (const auto &model : pack.models) placed += model.slot != 0;
    std::fprintf(stderr, "mods: toy pack %s, %zu models%s\n", pack.name.c_str(), placed,
                 pack.texture.empty() ? "" : " and a texture");
  }
  for (const auto &disc : iso_files) {
    const std::string path = upper(disc.path);
    if (path.rfind("DATA/MUL", 0) != 0 || path.size() < 13 || path.compare(path.size() - 4, 4, ".TMS") != 0) continue;
    const std::string stem = path.substr(0, path.size() - 4);
    const auto base = [&](const std::string &wanted) -> std::vector<uint8_t> {
      for (auto &item : given)
        if (upper(item.path) == wanted) return read_file(item.source);
      for (const auto &file : iso_files) {
        if (upper(file.path) != wanted) continue;
        std::vector<uint8_t> bytes = disc_bytes(file.lba, file.size);  // whole sectors
        bytes.resize(std::min<size_t>(bytes.size(), file.size));
        return bytes;
      }
      return {};
    };
    std::vector<int> material_base;
    const std::vector<uint8_t> tms = merge_toy_tms(base(stem + ".TMS"), toy_packs, material_base);
    const std::vector<uint8_t> glb_base = base(stem + ".GLB");
    if (glb_base.empty()) continue;
    const std::vector<uint8_t> glb = merge_toy_glb(glb_base, toy_packs, material_base);
    for (auto it = given.begin(); it != given.end();) {
      const std::string wanted = upper(it->path);
      it = wanted == stem + ".TMS" || wanted == stem + ".GLB" ? given.erase(it) : it + 1;
    }
    for (size_t i = 0; i < material_base.size(); ++i)
      if (!toy_packs[i].texture.empty() && material_base[i] < 0)
        std::fprintf(stderr, "mods: toy pack %s texture overlaps another in %s.TMS, left out\n",
                     toy_packs[i].name.c_str(), stem.c_str());
    given.push_back({stem + ".TMS", {}, tms, true});
    given.push_back({stem + ".GLB", {}, glb, true});
  }
  std::sort(given.begin(), given.end(), [](const Given &a, const Given &b) { return a.path < b.path; });
}

void build_mod_layout() {
  mod_files.clear();
  toy_packs.clear();
  served_directories.clear();
  past_first = past_end = 0;
  std::error_code error;
  if (mods_root.empty() || !std::filesystem::is_directory(mods_root, error) || iso_directories.empty()) return;

  struct Directory {
    IsoDirectory disc;
    uint32_t lba;
    std::vector<uint8_t> bytes;
    bool changed = false;
  };
  std::vector<Directory> directories;
  for (const auto &directory : iso_directories)
    directories.push_back({directory, directory.lba, disc_bytes(directory.lba, directory.size)});
  const auto directory_at = [&](const std::string &path) -> Directory * {
    for (auto &directory : directories)
      if (directory.disc.path == path) return &directory;
    return nullptr;
  };
  CdSector descriptor{};
  read_sector(track, uint64_t(track_first) + 16, descriptor);
  bool descriptor_changed = false;

  uint32_t next = std::max(volume_sectors, track_positions.empty() ? 0u : track_positions[0]);
  const uint32_t first = next;
  const auto place = [&](uint32_t size, uint32_t &lba) {
    if (next + sectors_of(size) + 150u > last_position) return false;
    lba = next;
    next += std::max(1u, sectors_of(size));
    return true;
  };
  const std::string mods = mods_root.string();

  // Each file the mods folder gives, by its disc path. A merged level
  // file has its bytes here and no source.
  struct Given {
    std::string path;
    std::filesystem::path source;
    std::vector<uint8_t> bytes;
    bool merged = false;
  };
  std::vector<Given> given;
  for (auto it = std::filesystem::recursive_directory_iterator(mods_root, error);
       !error && it != std::filesystem::recursive_directory_iterator(); it.increment(error)) {
    if (!it->is_regular_file(error)) continue;
    const std::string name = it->path().filename().string();
    if (name.empty() || name[0] == '.') continue;
    std::error_code relative_error;
    const std::string path = std::filesystem::relative(it->path(), mods_root, relative_error).generic_string();
    if (!relative_error) given.push_back({path, it->path(), {}, false});
  }
  std::sort(given.begin(), given.end(), [](const Given &a, const Given &b) { return a.path < b.path; });
  merge_toy_packs(given);

  for (const auto &item : given) {
    const std::string &path = item.path;
    const auto slash = path.rfind('/');
    const std::string name = slash == std::string::npos ? path : path.substr(slash + 1);
    const std::string folder = slash == std::string::npos ? "" : path.substr(0, slash);
    Directory *directory = directory_at(folder);
    if (!directory) {
      std::fprintf(stderr, "mods: skipped %s, the disc has no folder %s\n", path.c_str(), folder.c_str());
      continue;
    }
    uint64_t size64 = item.bytes.size();
    if (!item.merged) {
      size64 = std::filesystem::file_size(item.source, error);
      if (error) continue;
    }
    if (size64 >= 0x80000000u) continue;
    ModFile file{path, item.source, 0, uint32_t(size64)};
    if (item.merged) {
      file.bytes = item.bytes;
      file.loaded = true;
    }
    const size_t record = find_record(directory->bytes, name);
    const char *how = "replaces the disc file";
    if (record != SIZE_MAX) {
      uint8_t *at = directory->bytes.data() + record;
      if ((at[25] & 2u) != 0u) continue;
      file.lba = load_le32(at + 2);
      if (sectors_of(file.size) > sectors_of(load_le32(at + 10))) {
        if (!place(file.size, file.lba)) {
          std::fprintf(stderr, "mods: skipped %s, no room past the disc\n", path.c_str());
          continue;
        }
        how = "is larger, placed past the disc";
      }
      put_both(at + 2, file.lba);
      put_both(at + 10, file.size);
    } else {
      if (!iso_name(name)) {
        std::fprintf(stderr, "mods: skipped %s, a new file needs an upper case 8.3 name\n", path.c_str());
        continue;
      }
      if (!place(file.size, file.lba)) {
        std::fprintf(stderr, "mods: skipped %s, no room past the disc\n", path.c_str());
        continue;
      }
      // Copy the date of the directory's own record.
      const std::string id = name + ";1";
      std::vector<uint8_t> entry(33u + id.size() + (id.size() % 2u == 0u ? 1u : 0u), 0);
      entry[0] = uint8_t(entry.size());
      put_both(entry.data() + 2, file.lba);
      put_both(entry.data() + 10, file.size);
      std::memcpy(entry.data() + 18, directory->bytes.data() + 18, 7);
      entry[28] = 1;
      entry[31] = 1;
      entry[32] = uint8_t(id.size());
      std::memcpy(entry.data() + 33, id.data(), id.size());
      size_t last = directory->bytes.size() - user_sector_size;
      size_t used = sector_used(directory->bytes.data() + last);
      if (used + entry.size() > user_sector_size) {
        directory->bytes.resize(directory->bytes.size() + user_sector_size, 0);
        last += user_sector_size;
        used = 0;
      }
      std::memcpy(directory->bytes.data() + last + used, entry.data(), entry.size());
      how = "is new, placed past the disc";
    }
    directory->changed = true;
    if (item.merged)
      std::fprintf(stderr, "mods: %s with toy packs %s\n", path.c_str(), how);
    else
      std::fprintf(stderr, "mods: %s from %s %s\n", path.c_str(), mods.c_str(), how);
    mod_files.push_back(std::move(file));
  }

  // A directory that grew moves past the disc. Its own record, its
  // parent's record of it and its folders' parent records follow it.
  for (auto &directory : directories) {
    const uint32_t size = uint32_t(directory.bytes.size());
    if (sectors_of(size) <= sectors_of(directory.disc.size)) continue;
    if (!place(size, directory.lba)) {
      std::fprintf(stderr, "mods: no room past the disc for folder %s\n", directory.disc.path.c_str());
      mod_files.clear();
      return;
    }
    put_both(directory.bytes.data() + 2, directory.lba);
    put_both(directory.bytes.data() + 10, size);
    if (directory.disc.path.empty()) {
      put_both(descriptor.data() + 158, directory.lba);
      put_both(descriptor.data() + 166, size);
      descriptor_changed = true;
    } else {
      Directory *parent = directory_at(directory.disc.parent);
      const auto slash = directory.disc.path.rfind('/');
      const std::string name = slash == std::string::npos ? directory.disc.path : directory.disc.path.substr(slash + 1);
      const size_t record = parent ? find_record(parent->bytes, name) : SIZE_MAX;
      if (record == SIZE_MAX) continue;
      put_both(parent->bytes.data() + record + 2, directory.lba);
      put_both(parent->bytes.data() + record + 10, size);
      parent->changed = true;
    }
    for (auto &child : directories) {
      if (&child == &directory || child.disc.parent != directory.disc.path || child.disc.path.empty()) continue;
      // The second record of a folder is its parent.
      uint8_t *dot = child.bytes.data();
      uint8_t *parent_record = dot + dot[0];
      put_both(parent_record + 2, directory.lba);
      put_both(parent_record + 10, size);
      child.changed = true;
    }
  }
  if (next > first) {
    past_first = first;
    past_end = next;
  }
  for (auto &directory : directories)
    if (directory.changed) served_directories.push_back({directory.lba, std::move(directory.bytes)});
  if (descriptor_changed)
    served_directories.push_back({16u, std::vector<uint8_t>(descriptor.begin(), descriptor.end())});
}

// The user data of a modded sector: a changed directory, or a mod file.
bool overlay_user_sector(uint32_t lba, uint8_t *user) {
  for (const auto &directory : served_directories) {
    const uint32_t sectors = uint32_t(directory.bytes.size() / user_sector_size);
    if (lba < directory.lba || lba >= directory.lba + sectors) continue;
    std::memcpy(user, directory.bytes.data() + size_t(lba - directory.lba) * user_sector_size, user_sector_size);
    return true;
  }
  for (auto &file : mod_files) {
    if (lba < file.lba || lba >= file.lba + sectors_of(file.size)) continue;
    if (!file.loaded) {
      std::ifstream in(file.source, std::ios::binary);
      file.bytes.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
      file.loaded = true;
    }
    const size_t skip = size_t(lba - file.lba) * user_sector_size;
    std::memset(user, 0, user_sector_size);
    if (skip < file.bytes.size())
      std::memcpy(user, file.bytes.data() + skip, std::min<size_t>(user_sector_size, file.bytes.size() - skip));
    return true;
  }
  return false;
}

// A read runs on past the end of a file. On the disc it reads the next
// file; past the disc it reads zeros up to past_read_on beyond the moved
// files. Cabin Fever reads its TMS one sector past the end. Without the
// sector a moved TMS failed that read and the load waited 11 seconds.
// See docs/research/re/mod-files.md.
bool past_moved_files(uint32_t lba) {
  return past_end > past_first && lba >= past_first && lba < past_end + past_read_on;
}

// Past the disc a sector exists only as a mod's. Its header gives its
// position; the subheader is the volume descriptor's.
bool mod_raw_sector(uint32_t lba, CdRawSector &sector) {
  CdRawSector shape{};
  track.clear();
  track.seekg(static_cast<std::streamoff>((uint64_t(track_first) + 16u) * raw_sector_size));
  if (!track.read(reinterpret_cast<char *>(shape.data()), static_cast<std::streamsize>(shape.size()))) return false;
  sector.fill(0);
  if (!overlay_user_sector(lba, sector.data() + mode2_data_offset)) {
    if (!past_moved_files(lba)) return false;
    std::memset(sector.data() + mode2_data_offset, 0, user_sector_size);
  }
  std::memcpy(sector.data(), shape.data(), mode2_data_offset);
  const uint32_t position = lba + 150u;
  sector[12] = to_bcd(position / 75u / 60u);
  sector[13] = to_bcd(position / 75u % 60u);
  sector[14] = to_bcd(position % 75u);
  sector[15] = 2;
  return true;
}

}  // namespace

void set_cd_mods_dir(const std::filesystem::path &path) {
  mods_root = path;
  build_mod_layout();
}

bool mount_cd_track(const std::filesystem::path &path, uint32_t first, uint32_t count,
                    const std::vector<uint32_t> &positions) {
  std::ifstream image(path, std::ios::binary | std::ios::ate);
  if (!image || count <= 16 || positions.size() < 2 || positions.size() > 100 ||
      positions[0] >= 100u * 60u * 75u || positions.back() >= positions[0] ||
      !std::is_sorted(positions.begin() + 1, positions.end())) return false;
  const uint64_t end = (uint64_t(first) + count) * raw_sector_size;
  if (image.tellg() < static_cast<std::streamoff>(end)) return false;

  CdSector descriptor;
  if (!read_sector(image, uint64_t(first) + 16, descriptor) || descriptor[0] != 1 ||
      std::memcmp(descriptor.data() + 1, "CD001", 5) != 0 || descriptor[6] != 1) return false;

  track = std::move(image);
  track_first = first;
  track_count = count;
  track_positions = positions;
  index_iso();
  if (const char *mods = std::getenv("AM3D_MODS")) mods_root = mods;
  build_mod_layout();
  return true;
}

const std::vector<ToyPack> &cd_toy_packs() { return toy_packs; }

bool read_cd_mod_file(const std::string &path, std::vector<uint8_t> &bytes) {
  const auto same = [](const std::string &a, const std::string &b) {
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) {
      return std::toupper(static_cast<unsigned char>(x)) == std::toupper(static_cast<unsigned char>(y));
    });
  };
  for (const auto &file : mod_files) {
    if (!same(file.path, path)) continue;
    std::ifstream stream(file.source, std::ios::binary);
    if (!stream) return false;
    bytes.assign(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
    return true;
  }
  return false;
}

bool read_cd_sector(uint32_t lba, CdSector &sector) {
  if (overlay_user_sector(lba, sector.data())) return true;
  if (lba >= track_count) {
    if (!past_moved_files(lba)) return false;
    sector.fill(0);
    return true;
  }
  return read_sector(track, uint64_t(track_first) + lba, sector);
}

bool read_cd_raw_sector(uint32_t lba, CdRawSector &sector) {
  if (lba >= track_count) return mod_raw_sector(lba, sector);
  const auto offset =
      static_cast<std::streamoff>((uint64_t(track_first) + lba) * raw_sector_size);
  track.clear();
  track.seekg(offset);
  if (!track.read(reinterpret_cast<char *>(sector.data()),
                  static_cast<std::streamsize>(sector.size()))) {
    return false;
  }
  overlay_user_sector(lba, sector.data() + mode2_data_offset);
  return true;
}

bool mount_cd_audio(const std::filesystem::path &cue) {
  std::ifstream in(cue, std::ios::binary);
  if (!in) return false;
  std::vector<AudioFile> files;
  std::string line;
  uint32_t next = 0;
  while (std::getline(in, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    const auto start = line.find_first_not_of(" \t");
    if (start == std::string::npos) continue;
    line.erase(0, start);
    if (line.rfind("FILE ", 0) == 0) {
      const auto open = line.find('"'), close = line.rfind('"');
      if (open == std::string::npos || close <= open) return false;
      const auto path = cue.parent_path() / std::filesystem::u8path(line.substr(open + 1, close - open - 1));
      std::error_code error;
      const auto size = std::filesystem::file_size(path, error);
      if (error || size % raw_sector_size != 0) return false;
      files.push_back({path, next, uint32_t(size / raw_sector_size), false});
      next += uint32_t(size / raw_sector_size);
    } else if (line.rfind("TRACK ", 0) == 0 && !files.empty()) {
      files.back().audio = line.find("AUDIO") != std::string::npos;
    }
  }
  if (files.empty()) return false;
  audio_files = std::move(files);
  audio_stream.close();
  audio_open = SIZE_MAX;
  return true;
}

bool read_cd_audio_sector(uint32_t lba, CdRawSector &sector) {
  for (size_t index = 0; index < audio_files.size(); ++index) {
    const AudioFile &file = audio_files[index];
    if (lba < file.first || lba >= file.first + file.sectors) continue;
    if (!file.audio) {
      sector.fill(0);
      return true;
    }
    if (audio_open != index) {
      audio_stream.close();
      audio_stream.clear();
      audio_stream.open(file.path, std::ios::binary);
      audio_open = audio_stream ? index : SIZE_MAX;
      if (!audio_stream) return false;
    }
    audio_stream.clear();
    audio_stream.seekg(static_cast<std::streamoff>(uint64_t(lba - file.first) * raw_sector_size));
    return bool(audio_stream.read(reinterpret_cast<char *>(sector.data()),
                                  static_cast<std::streamsize>(sector.size())));
  }
  return false;
}

uint8_t cd_last_track_bcd() {
  return track_positions.empty() ? 0 : to_bcd(static_cast<uint32_t>(track_positions.size() - 1));
}

bool cd_track_time(uint8_t track_bcd, uint8_t &minutes, uint8_t &seconds) {
  const uint32_t tens = track_bcd >> 4u;
  const uint32_t ones = track_bcd & 0x0fu;
  const uint32_t track_number = tens * 10u + ones;
  if (tens > 9u || ones > 9u || track_number >= track_positions.size()) return false;
  const uint32_t total_seconds = track_positions[track_number] / 75u;
  minutes = to_bcd(total_seconds / 60u);
  seconds = to_bcd(total_seconds % 60u);
  return true;
}

}  // namespace am3d::recomp::detail
