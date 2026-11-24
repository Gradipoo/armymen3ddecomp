#include "fn_800452ac.h"
#include "fn_80045aa8.h"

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
        else if (strcmp(kind, "mem") == 0 && nmem < 64) {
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
        return 0;
    }
    if (addr == 0x80045aa8UL) {
        Fn80045aa8Mem mem;
        uint32_t v0;
        memset(&mem, 0, sizeof mem);
        (void)nmem;
        (void)mem_addr;
        (void)mem_val;
        v0 = fn_80045aa8((uint32_t)reg[4], &mem);
        printf("v0 %08lx\n", (unsigned long)v0);
        printf("store %08lx %08lx\n", 0x800d6a94UL, (unsigned long)mem.word_800d6a94);
        printf("store %08lx %08lx\n", 0x800d6a90UL, (unsigned long)mem.word_800d6a90);
        printf("store %08lx %08lx\n", 0x800ae67cUL, (unsigned long)mem.word_800ae67c);
        return 0;
    }
    fprintf(stderr, "unimplemented %08lx\n", addr);
    return 2;
}
