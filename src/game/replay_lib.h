#ifndef AM3D_REPLAY_LIB_H
#define AM3D_REPLAY_LIB_H

#include <stdint.h>

/* Library calls during replay. Each call must match the next traced
   call in order. The return value is the traced v0. This is not
   platform_stubs.c. */

typedef struct ReplayLib {
    uint32_t target;
    uint32_t arg[4];
    uint32_t v0;
    int nargs;
    int has_v0;
} ReplayLib;

void replay_lib_reset(void);
void replay_lib_push(const ReplayLib *call);
/* 0 when every traced call was consumed and none mismatched. */
int replay_lib_ok(void);
const char *replay_lib_error(void);
int32_t VSync(int32_t mode);
int32_t MemCardSync(int32_t mode, int32_t *cmds, int32_t *result);

#endif
