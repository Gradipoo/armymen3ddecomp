#include "bk_prefix.h"
#include "card_sync_wait.h"
#include "fn_800452ac.h"
#include "fn_80045aa8.h"
#include "replay_lib.h"

#include <stdio.h>
#include <string.h>

/* Replay one decompiled function from a text script on stdin.
   The script is registers and the memory words the trace read.
   Prints v0 and the words the function stored. */

static int hex_value(const char *text, unsigned long *out)
{
    return sscanf(text, "%lx", out) == 1;
}

int main(void)
{
    char line[128];
    unsigned long addr = 0;
    unsigned long reg[32];
    unsigned long mem_addr[64];
    unsigned long mem_val[64];
    int nmem = 0;
    int i;

    replay_lib_reset();

    for (i = 0; i < 32; i++)
        reg[i] = 0;
    while (fgets(line, sizeof line, stdin)) {
        char kind[16];
        char atext[32];
        char btext[32];
        unsigned long a = 0;
        unsigned long b = 0;
        if (sscanf(line, "%15s %31s %31s", kind, atext, btext) < 2)
            continue;
        if (!hex_value(atext, &a))
            continue;
        hex_value(btext, &b);
        if (strcmp(kind, "func") == 0)
            addr = a;
        else if (strcmp(kind, "a0") == 0)
            reg[4] = a;
        else if (strcmp(kind, "a1") == 0)
            reg[5] = a;
        else if (strcmp(kind, "a2") == 0)
            reg[6] = a;
        else if (strcmp(kind, "a3") == 0)
            reg[7] = a;
        else if (strcmp(kind, "lib") == 0) {
            unsigned long a1 = 0;
            unsigned long a2 = 0;
            unsigned long a3 = 0;
            unsigned long v0 = 0;
            if (sscanf(line, "lib %lx %lx %lx %lx %lx %lx", &a, &b, &a1, &a2, &a3, &v0) != 6) {
                fprintf(stderr, "invalid library call record\n");
                return 1;
            }
            ReplayLib call = {
                .target = (uint32_t)a,
                .arg = {(uint32_t)b, (uint32_t)a1, (uint32_t)a2, (uint32_t)a3},
                .v0 = (uint32_t)v0,
            };
            if (!replay_lib_push(&call)) {
                fprintf(stderr, "too many library calls\n");
                return 1;
            }
        } else if (strcmp(kind, "out") == 0) {
            if (sscanf(line, "out %lx %lx", &a, &b) != 2 ||
                !replay_lib_add_out((uint32_t)a, (uint32_t)b)) {
                fprintf(stderr, "invalid library output record\n");
                return 1;
            }
        } else if (strcmp(kind, "mem") == 0 && nmem < 64) {
            mem_addr[nmem] = a;
            mem_val[nmem] = b;
            nmem++;
        }
    }
    if (addr == 0x800452acUL) {
        Fn800452acMem mem;
        uint32_t v0;
        memset(&mem, 0, sizeof mem);
        v0 = fn_800452ac((uint32_t)reg[4], &mem);
        printf("v0 %08lx\n", (unsigned long)v0);
        if (reg[4] != 0) {
            printf("store %08lx %08lx\n", 0x800d6aa0UL, (unsigned long)mem.word_800d6aa0);
            printf("store %08lx %08lx\n", 0x800d6aa4UL, (unsigned long)mem.word_800d6aa4);
        }
        printf("store %08lx %08lx\n", 0x800ae680UL, (unsigned long)mem.word_800ae680);
        printf("store %08lx %08lx\n", 0x800ae684UL, (unsigned long)mem.word_800ae684);
        printf("store %08lx %08lx\n", 0x800d6a9cUL, (unsigned long)mem.word_800d6a9c);
        printf("store %08lx %08lx\n", 0x800d6a98UL, (unsigned long)mem.word_800d6a98);
        if (!replay_lib_ok()) {
            printf("lib %s\n", replay_lib_error());
            return 1;
        }
        return 0;
    }
    if (addr == 0x80045aa8UL) {
        Fn80045aa8Mem mem;
        uint32_t v0;
        memset(&mem, 0, sizeof mem);
        v0 = fn_80045aa8((uint32_t)reg[4], &mem);
        printf("v0 %08lx\n", (unsigned long)v0);
        printf("store %08lx %08lx\n", 0x800d6a94UL, (unsigned long)mem.word_800d6a94);
        printf("store %08lx %08lx\n", 0x800d6a90UL, (unsigned long)mem.word_800d6a90);
        printf("store %08lx %08lx\n", 0x800ae67cUL, (unsigned long)mem.word_800ae67c);
        if (!replay_lib_ok()) {
            printf("lib %s\n", replay_lib_error());
            return 1;
        }
        return 0;
    }
    if (addr == 0x80059b2cUL) {
        int8_t name[5] = {0};
        uint32_t selector;
        bool matched;

        for (i = 0; i < nmem; i++) {
            unsigned long offset = mem_addr[i] - reg[4];
            if (offset < sizeof name)
                name[offset] = (int8_t)(uint8_t)mem_val[i];
        }
        matched = parse_bk_prefix(name, &selector);
        printf("v0 %08x\n", (unsigned)matched);
        if (matched)
            printf("store %08lx %08lx\n", reg[5], (unsigned long)selector);
        if (!replay_lib_ok()) {
            fprintf(stderr, "lib %s\n", replay_lib_error());
            return 1;
        }
        return 0;
    }
    if (addr == 0x80059a9cUL) {
        int32_t command = 0;
        int32_t result = 0;
        if (reg[5] == reg[6]) {
            fprintf(stderr, "card sync output addresses must be distinct for replay\n");
            return 1;
        }
        replay_lib_bind_card_words((uint32_t)reg[5], &command, (uint32_t)reg[6], &result);
        int32_t v0 = wait_for_card_sync((uint32_t)reg[4], &command, &result);
        if (!replay_lib_ok()) {
            fprintf(stderr, "lib %s\n", replay_lib_error());
            return 1;
        }
        printf("v0 %08x\n", (unsigned)(uint32_t)v0);
        printf("store %08lx %08x\n", reg[5], (unsigned)(uint32_t)command);
        printf("store %08lx %08x\n", reg[6], (unsigned)(uint32_t)result);
        return 0;
    }
    if (addr == 0x80000001UL) {
        int32_t v0 = VSync((int32_t)reg[4]);
        if (!replay_lib_ok()) {
            fprintf(stderr, "lib %s\n", replay_lib_error());
            return 1;
        }
        printf("v0 %08lx\n", (unsigned long)(uint32_t)v0);
        return 0;
    }
    fprintf(stderr, "unimplemented %08lx\n", addr);
    return 2;
}
