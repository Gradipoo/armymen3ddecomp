// SPDX-License-Identifier: GPL-3.0-or-later
#include "cd_track.hpp"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <utility>

namespace am3d::recomp::detail {
namespace {

constexpr uint32_t raw_sector_size = 2352;
constexpr uint32_t mode2_data_offset = 24;
std::ifstream track;
uint32_t track_first;
uint32_t track_count;
std::vector<uint32_t> track_positions;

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

} // namespace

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
  return true;
}

bool read_cd_sector(uint32_t lba, CdSector &sector) {
  return lba < track_count && read_sector(track, uint64_t(track_first) + lba, sector);
}

bool read_cd_raw_sector(uint32_t lba, CdRawSector &sector) {
  if (lba >= track_count) return false;
  const auto offset =
      static_cast<std::streamoff>((uint64_t(track_first) + lba) * raw_sector_size);
  track.clear();
  track.seekg(offset);
  return bool(track.read(reinterpret_cast<char *>(sector.data()),
                         static_cast<std::streamsize>(sector.size())));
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

} // namespace am3d::recomp::detail
