#include "replay_lib.h"

#include <stdio.h>
#include <string.h>

#define REPLAY_LIB_MAX 64

static ReplayLib g_calls[REPLAY_LIB_MAX];
static int g_count;
static int g_index;
static char g_error[160];

void replay_lib_reset(void)
{
    g_count = 0;
    g_index = 0;
    g_error[0] = 0;
}

void replay_lib_push(const ReplayLib *call)
{
    if (g_count < REPLAY_LIB_MAX)
        g_calls[g_count++] = *call;
}

static uint32_t replay_lib_take(uint32_t target, const uint32_t *arg, int nargs)
{
    ReplayLib *call;
    int i;

    if (g_error[0])
        return 0;
    if (g_index >= g_count) {
        snprintf(g_error, sizeof g_error, "extra call %08x", target);
        return 0;
    }
    call = &g_calls[g_index++];
    if (call->target != target) {
        snprintf(g_error, sizeof g_error, "call expected %08x actual %08x",
                 call->target, target);
        return 0;
    }
    for (i = 0; i < nargs && i < call->nargs; i++) {
        if (arg[i] != call->arg[i]) {
            snprintf(g_error, sizeof g_error, "arg%d expected %08x actual %08x",
                     i, call->arg[i], arg[i]);
            return 0;
        }
    }
    return call->has_v0 ? call->v0 : 0;
}

int replay_lib_ok(void)
{
    if (g_error[0])
        return 0;
    if (g_index != g_count) {
        snprintf(g_error, sizeof g_error, "missing call %08x", g_calls[g_index].target);
        return 0;
    }
    return 1;
}

const char *replay_lib_error(void)
{
    return g_error;
}

int32_t VSync(int32_t mode)
{
    uint32_t arg = (uint32_t)mode;
    return (int32_t)replay_lib_take(0x8008549Cu, &arg, 1);
}

int32_t MemCardSync(int32_t mode, int32_t *cmds, int32_t *result)
{
    uint32_t arg[3];
    arg[0] = (uint32_t)mode;
    arg[1] = (uint32_t)(uintptr_t)cmds;
    arg[2] = (uint32_t)(uintptr_t)result;
    return (int32_t)replay_lib_take(0x8008EF2Cu, arg, 3);
}
