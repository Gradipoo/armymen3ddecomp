// SPDX-License-Identifier: GPL-3.0-or-later
#include "pad_tape.hpp"

#include <charconv>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <string>

namespace am3d::recomp {
namespace {

std::vector<std::uint32_t> read_hex_words(const std::filesystem::path& path, std::uint32_t maximum) {
    std::ifstream input(path, std::ios::binary);
    std::vector<std::uint32_t> words;
    std::string word;
    while (input >> word) {
        std::uint32_t value = 0;
        const auto parsed = std::from_chars(word.data(), word.data() + word.size(), value, 16);
        if (parsed.ec != std::errc{} || parsed.ptr != word.data() + word.size() || value > maximum) {
            throw std::invalid_argument("invalid hexadecimal word in pad tape");
        }
        words.push_back(value);
    }
    if (!input.eof() || words.empty()) {
        throw std::invalid_argument("could not read hexadecimal words from pad tape");
    }
    return words;
}

void write_word(std::ostream& out, std::uint16_t word) {
    out << std::hex << std::setw(4) << std::setfill('0') << word;
}

}  // namespace

std::vector<std::uint16_t> load_pad_tape(const std::filesystem::path& path) {
    const auto words = read_hex_words(path, 0xffffu);
    return {words.begin(), words.end()};
}

void save_pad_tape(const std::filesystem::path& path, const std::vector<std::uint16_t>& words) {
    if (words.empty()) throw std::invalid_argument("empty pad tape");
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) throw std::invalid_argument("could not write pad tape");
    out.exceptions(std::ios::failbit | std::ios::badbit);
    for (std::size_t index = 0; index < words.size(); ++index) {
        write_word(out, words[index]);
        out << '\n';
    }
}

std::vector<TwoPadFrame> load_two_pad_tape(const std::filesystem::path& path) {
    const auto words = read_hex_words(path, 0xffffu);
    if ((words.size() % 2u) != 0) {
        throw std::invalid_argument("two-pad tape must contain an even number of words");
    }
    std::vector<TwoPadFrame> frames;
    frames.reserve(words.size() / 2u);
    for (std::size_t index = 0; index < words.size(); index += 2u) {
        frames.push_back({static_cast<std::uint16_t>(words[index]),
                          static_cast<std::uint16_t>(words[index + 1u])});
    }
    return frames;
}

void save_two_pad_tape(const std::filesystem::path& path, const std::vector<TwoPadFrame>& frames) {
    if (frames.empty()) throw std::invalid_argument("empty two-pad tape");
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) throw std::invalid_argument("could not write two-pad tape");
    out.exceptions(std::ios::failbit | std::ios::badbit);
    for (const auto& frame : frames) {
        write_word(out, frame.pad1);
        out << ' ';
        write_word(out, frame.pad2);
        out << '\n';
    }
}

}  // namespace am3d::recomp
