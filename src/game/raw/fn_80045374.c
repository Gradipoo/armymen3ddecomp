/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80045374(void) {
    s32 sp10;
    ? sp70;
    s32 *var_v0_2;
    s32 temp_v0;
    s32 temp_v0_2;
    s32 temp_v1;
    s32 var_s1;
    s32 var_s2;
    s32 var_s3;
    s32 var_v1;
    u32 temp_a1;
    u32 temp_v0_3;
    u32 var_v0;

    D_800AE5FC = 0;
    D_800AE600 = 0;
    temp_v0 = func_8007D234(2);
    var_s1 = temp_v0;
    var_s2 = 0;
    var_v0 = var_s1 * 0;
loop_1:
    if (var_v0 < 0x3A98U) {
        var_s2 = func_80062434(&sp70, &D_800AE5F0);
        if (var_s2 == 0) {
            temp_v1 = var_s1;
            var_s1 = func_8007D234(2);
            if ((var_s1 != temp_v1) && (D_8007F9A8.unk0 != 0)) {
                M2C_BREAK(1);
            }
            var_v0 = var_s1 - temp_v0;
            if (var_s2 != 0) {
                goto block_7;
            }
            goto loop_1;
        }
        goto block_8;
    }
block_7:
    if (var_s2 != 0) {
block_8:
        func_80077FE8(&sp10);
        func_800781D0(&sp10, &sp70, 0);
        var_s3 = var_s1;
loop_9:
        func_8007D40C(3);
        temp_v0_2 = func_8007D234(2);
        if ((u32) (temp_v0_2 - var_s3) >= 0x3A99U) {
            func_80063608(&sp70);
            func_80062688(&sp70);
            var_s2 = func_80062434(&sp70, &D_800AE5F0);
            func_80077FE8(&sp10);
            func_800781D0(&sp10, &sp70, 0);
            var_s3 = temp_v0_2;
        }
        if (var_s2 != 0) {
            if ((func_8007823C(&sp10, 0) ^ 1) == 0) {
                if (sp10 != 0) {
                    temp_a1 = D_8007F9A8.unk28;
                    temp_v0_3 = temp_a1 + ((sp10 + 3) & ~3);
                    D_8007F9A8.unk28 = temp_v0_3;
                    if ((u32) D_8007F9A8.unk2C >= temp_v0_3) {
                        D_800AE5FC = temp_a1;
                    }
                }
                func_80062688(&sp70);
            } else {
                goto loop_9;
            }
        }
    }
    func_8007E290(D_8009F880 == 1);
    func_8007E248(0x7FFF);
    func_8007EAC8(&D_800D6A10, 0, 0x18);
    func_80045AA8();
    var_v1 = 0x17;
    var_v0_2 = &D_800D6A30 + 0x5C;
    do {
        *var_v0_2 = 0;
        var_v1 -= 1;
        var_v0_2 -= 4;
    } while (var_v1 >= 0);
    func_800452AC(1);
}
