/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8005B708(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5) {
    s32 var_a2;
    s32 var_a3;
    s32 var_v0_2;
    u16 var_a1;
    u32 temp_v1;
    u32 var_v0;
    u8 temp_v1_2;
    void *temp_s1;
    void *var_a0;

    D_800D8458.unkE8 = 0x53;
    D_800D8458.unkE9 = 0x43;
    func_8007F598(&D_800D8458 + 0x148, arg0, 0x20);
    D_800D8458.unkEA = 0x11;
    func_8007F598(&D_800D8458 + 0x168, arg1, 0x80);
    if (arg2 != 0) {
        D_800D8458.unkEA = 0x12;
        func_8007F598(&D_800D8458 + 0x1E8, arg2, 0x80);
        if (arg3 != 0) {
            D_800D8458.unkEA = 0x13;
            func_8007F598(&D_800D8458 + 0x268, arg3, 0x80);
        }
    }
    temp_s1 = &D_800D8458 + 0xEC;
    temp_v1 = (arg5 + func_80059C30(D_800D8458.unkEA) + 0x1FFF) & ~0x1FFF;
    D_800D8458.unk2E8 = temp_v1;
    D_800D8458.unkEB = (s8) (temp_v1 >> 0xD);
    memset(temp_s1, 0, 0x40);
    var_a3 = strlen(arg4);
    var_a0 = temp_s1;
    if (var_a3 >= 0x20) {
        var_a3 = 0x1F;
    }
    var_a2 = 0;
    if (var_a3 > 0) {
        do {
            temp_v1_2 = *(arg4 + var_a2);
            var_a1 = 0;
            if ((u32) (temp_v1_2 - 0x20) < 0x10U) {
                var_a1 = (((s32) (temp_v1_2 << 0x18) >> 0x17) + &D_800B3B10)->unk-40;
                var_v0 = var_a1 >> 8;
            } else {
                var_v0_2 = temp_v1_2 << 0x18;
                if ((u32) (temp_v1_2 - 0x30) >= 0xAU) {
                    if ((u32) (temp_v1_2 - 0x3A) < 7U) {
                        var_a1 = (((s32) (temp_v1_2 << 0x18) >> 0x17) + &D_800B3B34)->unk-74;
                        var_v0 = var_a1 >> 8;
                    } else {
                        var_v0_2 = temp_v1_2 << 0x18;
                        if ((u32) (temp_v1_2 - 0x41) < 0x1AU) {
                            goto block_13;
                        }
                        if ((u32) (temp_v1_2 - 0x5B) < 6U) {
                            var_a1 = (((s32) (temp_v1_2 << 0x18) >> 0x17) + &D_800B3B44)->unk-B6;
                            var_v0 = var_a1 >> 8;
                        } else {
                            if ((u32) (temp_v1_2 - 0x61) < 0x1AU) {
                                var_a1 = (s8) temp_v1_2 - 0x7DE0;
                            } else if ((u32) (temp_v1_2 - 0x7B) < 4U) {
                                var_a1 = (((s32) (temp_v1_2 << 0x18) >> 0x17) + &D_800B3B54)->unk-F6;
                            }
                            goto block_20;
                        }
                    }
                } else {
block_13:
                    var_a1 = (var_v0_2 >> 0x18) + 0x821F;
block_20:
                    var_v0 = var_a1 >> 8;
                }
            }
            var_a0->unk0 = (s8) var_v0;
            var_a0->unk1 = (s8) var_a1;
            var_a2 += 1;
            var_a0 = var_a0 + 1 + 1;
        } while (var_a2 < var_a3);
    }
}
