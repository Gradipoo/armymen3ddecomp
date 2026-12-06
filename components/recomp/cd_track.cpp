// SPDX-License-Identifier: GPL-3.0-or-later
#include "cd_track.hpp"
#include "resolver.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <fstream>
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

struct IsoFile {
  uint32_t lba;
  uint32_t size;
  std::string path;
};

std::vector<IsoFile> iso_files;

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
      if ((flags & 2u) != 0u) walk_directory(file_lba, file_size, rel, depth + 1);
      else iso_files.push_back({file_lba, file_size, rel});
      offset += rec_len;
    }
  }
}

void index_iso() {
  iso_files.clear();
  CdSector descriptor{};
  if (!read_sector(track, uint64_t(track_first) + 16, descriptor)) return;
  const uint32_t root_lba = load_le32(descriptor.data() + 158);
  const uint32_t root_size = load_le32(descriptor.data() + 166);
  walk_directory(root_lba, root_size, "", 0);
}

bool overlay_user_sector(uint32_t lba, uint8_t *user) {
  if (mods_root.empty()) return false;
  const std::string mods = mods_root.string();
  for (const auto &file : iso_files) {
    const uint32_t sectors = (file.size + user_sector_size - 1u) / user_sector_size;
    if (lba < file.lba || lba >= file.lba + sectors) continue;
    uint8_t *payload = nullptr;
    size_t size = 0;
    if (resolver_read(mods.c_str(), "", file.path.c_str(), &payload, &size) != 0) return false;
    const uint32_t skip = (lba - file.lba) * user_sector_size;
    std::memset(user, 0, user_sector_size);
    if (skip < size) {
      const size_t take = std::min<size_t>(user_sector_size, size - skip);
      std::memcpy(user, payload + skip, take);
    }
    std::free(payload);
    return true;
  }
  return false;
}

}  // namespace

void set_cd_mods_dir(const std::filesystem::path &path) {
  mods_root = path;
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
  if (const char *mods = std::getenv("AM3D_MODS")) set_cd_mods_dir(mods);
  return true;
}

bool read_cd_sector(uint32_t lba, CdSector &sector) {
  if (lba >= track_count) return false;
  if (overlay_user_sector(lba, sector.data())) return true;
  return read_sector(track, uint64_t(track_first) + lba, sector);
}

bool read_cd_raw_sector(uint32_t lba, CdRawSector &sector) {
  if (lba >= track_count) return false;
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
