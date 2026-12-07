#include "resolver.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_file(const char *dir, const char *rel, uint8_t **out, size_t *size)
{
    char path[1024];
    FILE *file;
    long length;
    uint8_t *buf;
    int n;

    if (!dir || !dir[0] || !rel || !rel[0])
        return -1;
    n = snprintf(path, sizeof path, "%s/%s", dir, rel);
    if (n < 0 || (size_t)n >= sizeof path)
        return -1;
    file = fopen(path, "rb");
    if (!file)
        return -1;
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return -1;
    }
    length = ftell(file);
    if (length < 0) {
        fclose(file);
        return -1;
    }
    if (fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return -1;
    }
    buf = malloc((size_t)length + 1u);
    if (!buf) {
        fclose(file);
        return -1;
    }
    if (length > 0 && fread(buf, 1, (size_t)length, file) != (size_t)length) {
        free(buf);
        fclose(file);
        return -1;
    }
    fclose(file);
    buf[length] = 0;
    *out = buf;
    *size = (size_t)length;
    return 0;
}

int resolver_read(const char *mods_dir, const char *disc_dir, const char *rel_path,
                  uint8_t **out, size_t *size)
{
    if (read_file(mods_dir, rel_path, out, size) == 0)
        return 0;
    return read_file(disc_dir, rel_path, out, size);
}

static uint32_t rotr32(uint32_t value, int bits)
{
    return (value >> bits) | (value << (32 - bits));
}

static void sha256_transform(uint32_t state[8], const uint8_t block[64])
{
    static const uint32_t k[64] = {
        0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u,
        0x923f82a4u, 0xab1c5ed5u, 0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
        0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u, 0xe49b69c1u, 0xefbe4786u,
        0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
        0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u,
        0x06ca6351u, 0x14292967u, 0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
        0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u, 0xa2bfe8a1u, 0xa81a664bu,
        0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
        0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au,
        0x5b9cca4fu, 0x682e6ff3u, 0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
        0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
    };
    uint32_t w[64];
    uint32_t a, b, c, d, e, f, g, h;
    int i;

    for (i = 0; i < 16; i++) {
        w[i] = ((uint32_t)block[i * 4] << 24) | ((uint32_t)block[i * 4 + 1] << 16) |
               ((uint32_t)block[i * 4 + 2] << 8) | (uint32_t)block[i * 4 + 3];
    }
    for (i = 16; i < 64; i++) {
        uint32_t s0 = rotr32(w[i - 15], 7) ^ rotr32(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = rotr32(w[i - 2], 17) ^ rotr32(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    a = state[0];
    b = state[1];
    c = state[2];
    d = state[3];
    e = state[4];
    f = state[5];
    g = state[6];
    h = state[7];
    for (i = 0; i < 64; i++) {
        uint32_t s1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
        uint32_t ch = (e & f) ^ ((~e) & g);
        uint32_t temp1 = h + s1 + ch + k[i] + w[i];
        uint32_t s0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t temp2 = s0 + maj;
        h = g;
        g = f;
        f = e;
        e = d + temp1;
        d = c;
        c = b;
        b = a;
        a = temp1 + temp2;
    }
    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
    state[5] += f;
    state[6] += g;
    state[7] += h;
}

static void sha256_update(uint32_t state[8], uint8_t block[64], uint64_t *bit_count,
                          size_t *filled, const uint8_t *data, size_t length)
{
    *bit_count += (uint64_t)length * 8u;
    while (length > 0) {
        size_t room = 64u - *filled;
        size_t take = length < room ? length : room;
        memcpy(block + *filled, data, take);
        *filled += take;
        data += take;
        length -= take;
        if (*filled == 64u) {
            sha256_transform(state, block);
            *filled = 0;
        }
    }
}

int resolver_hash(const char *mods_dir, const char *disc_dir,
                  const char *const *rel_paths, size_t count, char out_hex[65])
{
    static const char hex[] = "0123456789abcdef";
    uint32_t state[8] = {
        0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
        0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u
    };
    uint8_t block[64];
    uint64_t bit_count = 0;
    size_t filled = 0;
    size_t index;
    int i;

    if (!rel_paths || !out_hex)
        return -1;
    for (index = 0; index < count; index++) {
        uint8_t *payload = 0;
        size_t size = 0;
        uint8_t length_le[8];
        size_t name_len;

        if (!rel_paths[index] ||
            resolver_read(mods_dir, disc_dir, rel_paths[index], &payload, &size) != 0)
            return -1;
        name_len = strlen(rel_paths[index]);
        sha256_update(state, block, &bit_count, &filled, (const uint8_t *)rel_paths[index],
                      name_len);
        for (i = 0; i < 8; i++)
            length_le[i] = (uint8_t)((size >> (8 * i)) & 0xffu);
        sha256_update(state, block, &bit_count, &filled, length_le, 8);
        if (size > 0)
            sha256_update(state, block, &bit_count, &filled, payload, size);
        free(payload);
    }
    {
        uint8_t pad[64];
        uint64_t bits = bit_count;
        size_t pad_len;
        memset(pad, 0, sizeof pad);
        pad[0] = 0x80;
        pad_len = filled < 56u ? 56u - filled : 120u - filled;
        sha256_update(state, block, &bit_count, &filled, pad, pad_len);
        for (i = 7; i >= 0; i--) {
            pad[i] = (uint8_t)(bits & 0xffu);
            bits >>= 8;
        }
        sha256_update(state, block, &bit_count, &filled, pad, 8);
    }
    for (i = 0; i < 8; i++) {
        out_hex[i * 8] = hex[(state[i] >> 28) & 0xfu];
        out_hex[i * 8 + 1] = hex[(state[i] >> 24) & 0xfu];
        out_hex[i * 8 + 2] = hex[(state[i] >> 20) & 0xfu];
        out_hex[i * 8 + 3] = hex[(state[i] >> 16) & 0xfu];
        out_hex[i * 8 + 4] = hex[(state[i] >> 12) & 0xfu];
        out_hex[i * 8 + 5] = hex[(state[i] >> 8) & 0xfu];
        out_hex[i * 8 + 6] = hex[(state[i] >> 4) & 0xfu];
        out_hex[i * 8 + 7] = hex[state[i] & 0xfu];
    }
    out_hex[64] = 0;
    return 0;
}
