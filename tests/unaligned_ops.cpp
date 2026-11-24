#include "host.hpp"

#include <cstdio>
#include <cstdint>

// Byte model of the R3000 little-endian unaligned ops.
// LWL writes the byte at addr into the high byte of the register, and bytes
// at lower addresses down to the word boundary into the next lower bytes.
// LWR writes the byte at addr into the low byte, and bytes at higher
// addresses up to the word boundary into the next higher bytes.
// SWL and SWR store those same bytes back. Bytes outside that span stay.

static uint32_t mem_word(Host& h, uint32_t addr) { return h.read32(addr); }

static uint32_t ref_lwl(uint32_t cur, uint32_t addr, Host& h) {
    uint32_t aligned = addr & ~3u;
    uint32_t off = addr & 3u;
    uint32_t word = mem_word(h, aligned);
    uint32_t out = cur;
    for (uint32_t i = 0; i <= off; i++) {
        uint32_t b = (word >> (i * 8)) & 0xffu;
        uint32_t slot = 24u - (off - i) * 8u;
        out = (out & ~(0xffu << slot)) | (b << slot);
    }
    return out;
}

static uint32_t ref_lwr(uint32_t cur, uint32_t addr, Host& h) {
    uint32_t aligned = addr & ~3u;
    uint32_t off = addr & 3u;
    uint32_t word = mem_word(h, aligned);
    uint32_t out = cur;
    for (uint32_t i = off; i < 4; i++) {
        uint32_t b = (word >> (i * 8)) & 0xffu;
        uint32_t slot = (i - off) * 8u;
        out = (out & ~(0xffu << slot)) | (b << slot);
    }
    return out;
}

static void ref_swl(Host& h, uint32_t cur, uint32_t addr) {
    uint32_t aligned = addr & ~3u;
    uint32_t off = addr & 3u;
    uint32_t word = mem_word(h, aligned);
    for (uint32_t i = 0; i <= off; i++) {
        uint32_t slot = 24u - (off - i) * 8u;
        uint32_t b = (cur >> slot) & 0xffu;
        word = (word & ~(0xffu << (i * 8))) | (b << (i * 8));
    }
    h.write32(aligned, word);
}

static void ref_swr(Host& h, uint32_t cur, uint32_t addr) {
    uint32_t aligned = addr & ~3u;
    uint32_t off = addr & 3u;
    uint32_t word = mem_word(h, aligned);
    for (uint32_t i = off; i < 4; i++) {
        uint32_t slot = (i - off) * 8u;
        uint32_t b = (cur >> slot) & 0xffu;
        word = (word & ~(0xffu << (i * 8))) | (b << (i * 8));
    }
    h.write32(aligned, word);
}

static int g_fail = 0;

static void expect(const char* op, int off, uint32_t got, uint32_t want) {
    if (got == want) return;
    g_fail++;
    std::printf("mismatch %s off %d got %08x want %08x\n", op, off, got, want);
}

int unaligned_ops_test(Host& h) {
    const uint32_t base = 0x80100000u;
    const uint8_t pat[8] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88};
    for (int i = 0; i < 8; i++) h.write8(base + static_cast<uint32_t>(i), pat[i]);
    const uint32_t prior = 0xa1b2c3d4u;
    for (int off = 0; off < 4; off++) {
        uint32_t addr = base + static_cast<uint32_t>(off);
        expect("lwl", off, h.lwl(prior, addr), ref_lwl(prior, addr, h));
        expect("lwr", off, h.lwr(prior, addr), ref_lwr(prior, addr, h));
    }
    for (int off = 0; off < 4; off++) {
        uint32_t addr = base + static_cast<uint32_t>(off);
        for (int i = 0; i < 8; i++) h.write8(base + static_cast<uint32_t>(i), pat[i]);
        h.swl(prior, addr);
        uint32_t host_word = h.read32(base);
        for (int i = 0; i < 8; i++) h.write8(base + static_cast<uint32_t>(i), pat[i]);
        ref_swl(h, prior, addr);
        expect("swl", off, host_word, h.read32(base));
        for (int i = 0; i < 8; i++) h.write8(base + static_cast<uint32_t>(i), pat[i]);
    }
    for (int off = 0; off < 4; off++) {
        uint32_t addr = base + static_cast<uint32_t>(off);
        for (int i = 0; i < 8; i++) h.write8(base + static_cast<uint32_t>(i), pat[i]);
        h.swr(prior, addr);
        uint32_t host_word = h.read32(base);
        for (int i = 0; i < 8; i++) h.write8(base + static_cast<uint32_t>(i), pat[i]);
        ref_swr(h, prior, addr);
        expect("swr", off, host_word, h.read32(base));
        for (int i = 0; i < 8; i++) h.write8(base + static_cast<uint32_t>(i), pat[i]);
    }

    // The boot save copies 17 bytes from an address that is 1 past a word.
    const char date[] = "1999020811000000";
    uint32_t src = base + 1u;
    h.write8(base, 0x20);
    for (int i = 0; date[i]; i++) h.write8(src + static_cast<uint32_t>(i), static_cast<uint8_t>(date[i]));
    h.write8(src + 16u, 0);
    uint32_t dst = base + 0x40u;
    for (int i = 0; i < 20; i++) h.write8(dst + static_cast<uint32_t>(i), 0x5a);
    uint32_t s = src;
    uint32_t d = dst;
    for (int n = 0; n < 4; n++) {
        uint32_t t = 0xa5a5a5a5u;
        t = h.lwr(t, s);
        t = h.lwl(t, s + 3u);
        h.write32(d, t);
        s += 4u;
        d += 4u;
    }
    h.write8(d, h.read8(s));
    std::printf("save in ");
    for (int i = 0; i < 17; i++) std::printf("%02x", h.read8(src + static_cast<uint32_t>(i)));
    std::printf("\nsave out ");
    for (int i = 0; i < 17; i++) std::printf("%02x", h.read8(dst + static_cast<uint32_t>(i)));
    std::printf("\n");
    for (int i = 0; i < 17; i++) {
        if (h.read8(src + static_cast<uint32_t>(i)) != h.read8(dst + static_cast<uint32_t>(i))) {
            g_fail++;
            std::printf("save byte %d mismatch\n", i);
        }
    }
    if (g_fail == 0) std::printf("unaligned ops match\n");
    else std::printf("unaligned mismatches %d\n", g_fail);
    return g_fail == 0 ? 0 : 1;
}
