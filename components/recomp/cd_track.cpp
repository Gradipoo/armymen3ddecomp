// SPDX-License-Identifier: GPL-3.0-or-later
#include "cd_track.hpp"
#include "resolver.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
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
  bool reported = false;  // its first modded read was logged
};

std::vector<IsoFile> iso_files;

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
  for (auto &file : iso_files) {
    const uint32_t sectors = (file.size + user_sector_size - 1u) / user_sector_size;
    if (lba < file.lba || lba >= file.lba + sectors) continue;
    uint8_t *payload = nullptr;
    size_t size = 0;
    if (resolver_read(mods.c_str(), "", file.path.c_str(), &payload, &size) != 0) return false;
    if (!file.reported) {
      file.reported = true;
      std::fprintf(stderr, "mods: %s from %s\n", file.path.c_str(), mods.c_str());
    }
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
