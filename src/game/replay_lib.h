#ifndef AM3D_REPLAY_LIB_H
#define AM3D_REPLAY_LIB_H

#include <stdint.h>

/* Library calls during replay. Each call must match the next traced
   call in order. The return value is the traced v0. This is not
   platform_stubs.c. */

typedef struct ReplayOut {
    uint32_t guest;
    uint32_t word;
} ReplayOut;

typedef struct ReplayLib {
    uint32_t target;
    uint32_t arg[4];
    uint32_t v0;
    ReplayOut out[2];
    int nout;
} ReplayLib;

void replay_lib_reset(void);
int replay_lib_push(const ReplayLib *call);
int replay_lib_add_out(uint32_t guest, uint32_t word);
void replay_lib_bind_card_words(uint32_t command_guest, int32_t *command,
                                uint32_t result_guest, int32_t *result);
/* Nonzero when every traced call was consumed and none mismatched. */
int replay_lib_ok(void);
const char *replay_lib_error(void);
int32_t VSync(int32_t mode);
int32_t MemCardSync(int32_t mode, int32_t *cmds, int32_t *result);

#endif
