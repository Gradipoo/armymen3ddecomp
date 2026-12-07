/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007F0B8(s32 arg0) {
    ? *var_s1;
    u32 var_s2;
    u32 var_v1;
    void *temp_s0;
    void *var_s0;

    if (arg0 != 0) {
        var_s2 = 0;
        var_s1 = &D_800E1BA8;
        do {
            temp_s0 = var_s1->unk8;
            if (temp_s0 != NULL) {
                var_v1 = var_s1->unkC + arg0;
                var_s0 = temp_s0 + 4;
                if (var_v1 >= (u16) temp_s0->unk2) {
                    if (var_s0->unk2 == 0) {
                        func_80065304(var_s2, 0U, 0U);
                        var_s0 = NULL;
                    } else {
                        func_80065304(var_s2, temp_s0->unk4, var_s0->unk1);
                    }
                    var_s1->unk8 = var_s0;
                    var_v1 = 0;
                }
                var_s1->unkC = var_v1;
            }
            var_s2 += 1;
            var_s1 += 8;
        } while (var_s2 < 8U);
    }
}

void func_8007F178(void *arg0, void *arg1, void *arg2, s32 arg3) {
    void *sp18;
    s32 sp1C;
    s32 temp_lo;
    s32 temp_s0;
    s32 temp_t3;
    s32 temp_t4;
    s32 temp_t8;
    s32 var_a3;
    s32 var_t0;
    s32 var_t2;
    s32 var_t2_2;
    u32 var_v0;
    u32 var_v1;
    void *var_a1;
    void *var_a2;

    unksp10 = arg0;
    unksp14 = arg1;
    sp18 = arg2;
    sp1C = arg3;
    temp_s0 = -func_8007E198();
    temp_t8 = -func_8007E1A8();
    var_a1 = arg1;
    var_a2 = arg2;
    var_a3 = arg3;
    M2C_ERROR(/* unknown instruction: ctc2 $t0, $0 */);
    M2C_ERROR(/* unknown instruction: ctc2 $t1, $1 */);
    M2C_ERROR(/* unknown instruction: ctc2 $t0, $2 */);
    M2C_ERROR(/* unknown instruction: ctc2 $t1, $3 */);
    M2C_ERROR(/* unknown instruction: ctc2 $t0, $4 */);
    M2C_ERROR(/* unknown instruction: ctc2 $t1, $5 */);
    M2C_ERROR(/* unknown instruction: ctc2 $t0, $6 */);
    M2C_ERROR(/* unknown instruction: ctc2 $t1, $7 */);
    var_v0 = var_a1->unk4;
loop_1:
    M2C_ERROR(/* unknown instruction: mtc2 $t6, $0 */);
    M2C_ERROR(/* unknown instruction: mtc2 $t7, $1 */);
    var_v1 = var_v0 >> 0x1F;
    var_a1 += 8;
    M2C_ERROR(/* unknown instruction: rtps */);
loop_2:
    var_v0 = var_a1->unk4;
    var_t0 = M2C_ERROR(/* unknown instruction: mfc2 $t0, $19 */);
    M2C_ERROR(/* unknown instruction: swc2 $14, ($a2) */);
    if ((var_t0 + temp_s0) < 0) {
        goto block_3;
    }
    if ((var_t0 + temp_t8) < 0) {
        if ((var_t0 - ((u32) M2C_ERROR(/* unknown instruction: cfc2 $t5, $26 */) >> 1)) <= 0) {
            M2C_ERROR(/* unknown instruction: mvmva 0x1, 0x0, 0x0, 0x0, 0x0 */);
            var_t0 = M2C_ERROR(/* unknown instruction: mfc2 $t0, $27 */);
            temp_lo = (s32) (M2C_ERROR(/* unknown instruction: cfc2 $at, $26 */) << 0x10) / var_t0;
            temp_t3 = ((s32) (temp_lo * M2C_ERROR(/* unknown instruction: mfc2 $t3, $25 */)) >> 0x10) + ((u32) M2C_ERROR(/* unknown instruction: cfc2 $t2, $24 */) >> 0x10);
            var_t2 = temp_t3;
            if (var_t2 < 0) {
                var_t2 = -var_t2;
            }
            if ((var_t2 - 0x400) < 0) {
                temp_t4 = ((s32) (temp_lo * M2C_ERROR(/* unknown instruction: mfc2 $t4, $26 */)) >> 0x10) + ((u32) M2C_ERROR(/* unknown instruction: cfc2 $t2, $25 */) >> 0x10);
                var_t2_2 = temp_t4;
                if (var_t2_2 < 0) {
                    var_t2_2 = -var_t2_2;
                }
                if ((var_t2_2 - 0x400) < 0) {
                    var_a2->unk0 = (s32) ((temp_t4 << 0x10) | (temp_t3 & 0xFFFF));
                    goto block_13;
                }
                goto block_3;
            }
            goto block_3;
        }
block_13:
        var_a2->unk4 = (s32) ((M2C_ERROR(/* unknown instruction: mfc2 $t1, $8 */) << 0x10) | var_t0);
    } else {
block_3:
        var_a2->unk4 = -1;
    }
    var_a2 += 8;
    if (var_v1 == 0) {
        goto loop_1;
    }
    var_a3 -= 1;
    if (var_a3 != 0) {
        M2C_ERROR(/* unknown instruction: ctc2 $t0, $0 */);
        M2C_ERROR(/* unknown instruction: ctc2 $t1, $1 */);
        M2C_ERROR(/* unknown instruction: ctc2 $t0, $2 */);
        M2C_ERROR(/* unknown instruction: ctc2 $t1, $3 */);
        M2C_ERROR(/* unknown instruction: ctc2 $t0, $4 */);
        M2C_ERROR(/* unknown instruction: ctc2 $t1, $5 */);
        M2C_ERROR(/* unknown instruction: ctc2 $t0, $6 */);
        M2C_ERROR(/* unknown instruction: ctc2 $t1, $7 */);
        M2C_ERROR(/* unknown instruction: mtc2 $t6, $0 */);
        M2C_ERROR(/* unknown instruction: mtc2 $t7, $1 */);
        var_v1 = var_v0 >> 0x1F;
        M2C_ERROR(/* unknown instruction: rtps */);
        var_a1 += 8;
        goto loop_2;
    }
}
