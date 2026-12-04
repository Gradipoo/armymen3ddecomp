// SPDX-License-Identifier: GPL-3.0-or-later
#include "cd_track.hpp"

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
uint8_t last_track_bcd;

bool read_sector(std::ifstream &stream, uint64_t lba, CdSector &sector) {
  const auto offset = static_cast<std::streamoff>(lba * raw_sector_size + mode2_data_offset);
  stream.clear();
  stream.seekg(offset);
  return bool(stream.read(reinterpret_cast<char *>(sector.data()),
                          static_cast<std::streamsize>(sector.size())));
}

} // namespace

bool mount_cd_track(const std::filesystem::path &path, uint32_t first, uint32_t count,
                    uint32_t last_track) {
  std::ifstream image(path, std::ios::binary | std::ios::ate);
  if (!image || count <= 16 || last_track == 0 || last_track > 99) return false;
  const uint64_t end = (uint64_t(first) + count) * raw_sector_size;
  if (image.tellg() < static_cast<std::streamoff>(end)) return false;

  CdSector descriptor;
  if (!read_sector(image, uint64_t(first) + 16, descriptor) || descriptor[0] != 1 ||
      std::memcmp(descriptor.data() + 1, "CD001", 5) != 0 || descriptor[6] != 1) return false;

  track = std::move(image);
  track_first = first;
  track_count = count;
  last_track_bcd = uint8_t((last_track / 10u) * 16u + last_track % 10u);
  return true;
}

bool read_cd_sector(uint32_t lba, CdSector &sector) {
  return lba < track_count && read_sector(track, uint64_t(track_first) + lba, sector);
}

uint8_t cd_last_track_bcd() {
  return last_track_bcd;
}

} // namespace am3d::recomp::detail
